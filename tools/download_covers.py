#!/usr/bin/env python3
"""Download cover art for Discogs export, with exact-release preference and a source audit."""
import csv
import difflib
import getpass
import html
import io
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent
CSVFILE = ROOT / 'collection.csv'
OUT = ROOT / 'Vinyl_Covers_PNG'
UA = 'PersonalVinylCoverArchive/1.0 (Personal noncommercial Discogs collection manager)'
TIMEOUT = 20

def cleaned(s):
    s = unicodedata.normalize('NFKD', str(s or ''))
    s = ''.join(c for c in s if not unicodedata.combining(c))
    return re.sub(r'[^a-z0-9]+', ' ', s.lower()).strip()

def safe_filename(s):
    s = unicodedata.normalize('NFKD', str(s or ''))
    s = ''.join(c for c in s if not unicodedata.combining(c))
    s = re.sub(r'[\\/:*?"<>|\x00-\x1f]', '-', s).strip().rstrip('.')
    s = re.sub(r'\s+', ' ', s)
    return s[:105].strip() or 'Untitled'

def req(url, accept='*/*', auth_token=None):
    headers={'User-Agent':UA, 'Accept':accept}
    if auth_token:
        headers['Authorization']='Discogs token='+auth_token
    request=urllib.request.Request(url,headers=headers)
    with urllib.request.urlopen(request,timeout=TIMEOUT) as response:
        return response.read(),response.headers.get('Content-Type','')

def api_release(release_id, token):
    raw,_=req('https://api.discogs.com/releases/'+str(release_id), 'application/vnd.discogs.v2.plaintext+json', token)
    return json.loads(raw)

def discogs_front_image(release_id, token):
    if not token:
        return None
    data=api_release(release_id,token)
    images=data.get('images') or []
    if not images:
        return None
    images.sort(key=lambda im: (im.get('type')!='primary', -im.get('width',0)*im.get('height',0)))
    img=images[0]
    return img.get('uri') or img.get('uri150')

def discogs_page_og(release_id):
    # Best effort fallback for a public Discogs web page. Some regions receive 403.
    raw,_=req('https://www.discogs.com/release/'+str(release_id), 'text/html')
    text=raw.decode('utf-8','replace')
    for pattern in [r'<meta\s+property="og:image"\s+content="([^"]+)"',r'<meta\s+content="([^"]+)"\s+property="og:image"']:
        m=re.search(pattern,text,re.IGNORECASE)
        if m: return html.unescape(m.group(1))
    return None

def similarity(a,b):
    return difflib.SequenceMatcher(None,cleaned(a),cleaned(b)).ratio()

def normalize_artist(s):
    s=re.sub(r'\s*\(\d+\)', '',s)
    s=re.sub(r'\s+and\s+', ' & ',s,flags=re.I)
    return s.strip()

def itunes_candidate(row):
    artist=normalize_artist(row['Artist'])
    title=row['Title']
    query=artist+' '+title
    url='https://itunes.apple.com/search?'+urllib.parse.urlencode({'term':query, 'media':'music','entity':'album','limit':50,'country':'US'})
    raw,_=req(url,'application/json')
    data=json.loads(raw)
    candidates=[]
    for item in data.get('results',[]):
        if not item.get('artworkUrl100'):continue
        ts=similarity(title,item.get('collectionName',''))
        arts=normalize_artist(item.get('artistName',''))
        ast=similarity(artist,arts)
        # prioritize title to avoid getting same artist's different album
        score=0.72*ts + 0.28*ast
        if ts>=0.73 and (ast>=0.45 or ts>=0.97):
            candidates.append((score,ts,ast,item))
    if not candidates:return None
    score,ts,ast,item=max(candidates,key=lambda x:x[0])
    if score<0.70:return None
    url=item['artworkUrl100']
    url=re.sub(r'\d+x\d+bb', '1200x1200bb',url)
    url=re.sub(r'\d+x\d+-\d+','1200x1200-75',url)
    return url, 'iTunes album-level', round(score,3), item.get('collectionName','')

def deezer_candidate(row):
    artist=normalize_artist(row['Artist'])
    title=row['Title']
    # Deezer endpoint sometimes blocks cross-region traffic, so failure is expected.
    search='artist:"'+artist+'" album:"'+title+'"'
    url='https://api.deezer.com/search/album?'+urllib.parse.urlencode({'q':search,'limit':30})
    raw,_=req(url,'application/json')
    data=json.loads(raw)
    candidates=[]
    for item in data.get('data',[]):
        img=item.get('cover_xl') or item.get('cover_big')
        if not img: continue
        ts=similarity(title,item.get('title',''))
        ar=normalize_artist((item.get('artist') or {}).get('name',''))
        ars=similarity(artist,ar)
        score=0.72*ts+0.28*ars
        if ts>=.73 and (ars>=.45 or ts>=.97):candidates.append((score,img,item['title']))
    if not candidates:return None
    score,img,name=max(candidates, key=lambda x:x[0])
    if score<0.70:return None
    return img,'Deezer album-level',round(score,3),name

def getimage(url):
    binary,mime=req(url,'image/*')
    if len(binary)<3000:
        raise RuntimeError('Response too small for cover art')
    magic=binary[:16]
    if not (magic.startswith(b'\xff\xd8\xff') or magic.startswith(b'\x89PNG') or magic[:4]==b'RIFF' or magic[:4] in (b'GIF8',b'II*\x00',b'MM\x00*')):
        raise RuntimeError('Image download did not contain supported image data')
    return binary

def save_png(binary, destination):
    destination.parent.mkdir(parents=True,exist_ok=True)
    tmp=destination.with_suffix('.source.png' if binary.startswith(b'\x89PNG') else '.source.gif' if binary.startswith(b'GIF8') else '.source.jpg')
    tmp.write_bytes(binary)
    # macOS sips converts images without Python packages. Pillow is an optional fallback.
    if sys.platform=='darwin':
        proc=subprocess.run(['sips','-s','format','png',str(tmp),'--out',str(destination)],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        if proc.returncode!=0:
            tmp.unlink(missing_ok=True)
            raise RuntimeError('macOS image conversion failed: '+proc.stderr.decode('utf-8','ignore').strip()[:200])
    else:
        try:
            from PIL import Image
            with Image.open(tmp) as im:
                im.convert('RGB').save(destination,'PNG',optimize=True)
        except ImportError:
            tmp.unlink(missing_ok=True)
            raise RuntimeError('PNG conversion requires macOS sips or Python Pillow')
    tmp.unlink(missing_ok=True)
    if not destination.exists() or destination.stat().st_size<2000:
        raise RuntimeError('Output PNG could not be verified')

def get_png_for_row(row,filename,token,public_page_status):
    release_id=row['release_id']
    candidates=[]
    errors=[]
    if token:
        try:
            u=discogs_front_image(release_id,token)
            if u:candidates.append((u,'Discogs exact release',1.0,''))
            else:errors.append('Discogs release has no image')
        except Exception as e:errors.append('Discogs API: '+str(e)[:90])
    if public_page_status[0]:
        try:
            u=discogs_page_og(release_id)
            if u:candidates.append((u,'Discogs public release page',0.97,''))
        except urllib.error.HTTPError as e:
            if e.code in (401,403,429):public_page_status[0]=False
            errors.append('Discogs page: HTTP '+str(e.code))
        except Exception as e:errors.append('Discogs page: '+str(e)[:75])
    # First attempt pressing-specific cover artwork.
    for url,source,score,label in candidates:
        try:
            binary=getimage(url)
            save_png(binary,OUT/filename)
            return {'filename':filename,'source':source,'score':score,'source_title':label, 'url':url,'error':''}
        except Exception as e: errors.append(source+': '+str(e)[:100])
    # Only then fall back to album-level artwork; never label fallback as exact.
    for resolver in (itunes_candidate,deezer_candidate):
        try:
            candidate=resolver(row)
            if not candidate:continue
            url,source,score,label=candidate
            binary=getimage(url)
            save_png(binary,OUT/filename)
            return {'filename':filename,'source':source,'score':score,'source_title':label, 'url':url,'error':''}
        except Exception as e:errors.append(resolver.__name__+': '+str(e)[:90])
    return {'filename':'','source':'UNRESOLVED','score':0,'source_title':'','url':'','error':' | '.join(errors)[:500]}

def write_report(rows):
    columns=['number','artist','album','release_id','discogs_release_url','filename','source','score','source_title','image_url','error']
    with (OUT/'cover_sources.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=columns);w.writeheader();w.writerows(rows)
    missing=[r for r in rows if not r['filename']]
    with (OUT/'UNMATCHED.txt').open('w',encoding='utf-8') as f:
        f.write('Cover files that could not be downloaded automatically\n\n')
        if not missing:f.write('None. All rows have images, but album-level matches still require manual review.\n')
        for r in missing:
            f.write('{number:02d}. {artist} - {album}\n    {discogs_release_url}\n    {error}\n\n'.format(**r))
    with (OUT/'REVIEW_FIRST.txt').open('w',encoding='utf-8') as f:
        f.write('Discogs exact-release images are labeled "Discogs exact release" or "Discogs public release page".\n')
        f.write('Images from iTunes and Deezer are ALBUM-LEVEL FALLBACKS: verify they match your physical jacket.\n')
        f.write('The source file cover_sources.csv contains one row per release and shows match source.\n')
        f.write('The downloaded covers are for your personal album-library use.\n')
        f.write('Sizes may differ because the source artwork varies by release.\n')
    gallery=['<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">',
             '<title>Vinyl Cover Verification</title><style>body{font-family:-apple-system,BlinkMacSystemFont,Arial;background:#17191f;color:#f3f3f3;margin:28px}h1{margin-bottom:6px}p{color:#c7c9ce}.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(180px,1fr));gap:18px}.c{background:#262935;border-radius:10px;padding:12px}img{width:100%;aspect-ratio:1;object-fit:contain;background:#18191d;border-radius:6px}small{color:#c4c7ca}a{color:#c7b3ff}</style>',
             '<h1>Your Discogs cover gallery</h1><p>Verify each picture matches your physical sleeve. Album-level matches are not exact-pressing verified.</p><div class="grid">']
    for r in rows:
        image='<img src="'+html.escape(r['filename'],quote=True)+'" alt="Cover">' if r['filename'] else '<div style="aspect-ratio:1;display:grid;place-items:center;color:#ffc1c1">Missing image</div>'
        gallery.append('<div class="c">'+image+'<p><b>'+html.escape(r['artist'])+'</b><br>'+html.escape(r['album'])+'</p><small>'+html.escape(r['source'])+'</small><p><a href="'+html.escape(r['discogs_release_url'],quote=True)+'" target="_blank">Exact Discogs release</a></p></div>')
    gallery.append('</div></html>')
    (OUT/'VERIFY_COVERS.html').write_text('\n'.join(gallery),encoding='utf-8')

def run():
    if not CSVFILE.exists():sys.exit('Missing collection.csv; place your own Discogs collection export beside this script.')
    with CSVFILE.open(encoding='utf-8-sig',newline='') as f: rows=list(csv.DictReader(f))
    print('\nVINYL COVER DOWNLOAD — '+str(len(rows))+' releases')
    print('Source: your Discogs collection export.\n')
    print('For exact pressing-specific cover images, Discogs may require a personal access token.')
    print('Get yours at https://www.discogs.com/settings/developers (if you want).')
    print('It is entered ONLY on your own Mac and is never written to any output file.')
    print('Press Enter to skip; then publicly available album artwork will be used where available.\n')
    try:token=getpass.getpass('Discogs personal access token (optional, hidden): ').strip()
    except (KeyboardInterrupt,EOFError):token=''
    OUT.mkdir(exist_ok=True)
    results=[]
    used=set()
    public_page_status=[True]
    for i,row in enumerate(rows,1):
        artist=row['Artist'];title=row['Title']; rid=row['release_id']
        base=safe_filename(artist)+' - '+safe_filename(title)+' [Discogs '+str(rid)+']'
        fname=base+'.png'
        if fname in used:fname=base+' '+str(i)+'.png'
        used.add(fname)
        print('[{}/{}] {} — {}'.format(i,len(rows),artist,title),flush=True)
        info=get_png_for_row(row,fname,token,public_page_status)
        result={'number':i,'artist':artist,'album':title,'release_id':rid,
                'discogs_release_url':'https://www.discogs.com/release/'+str(rid),
                'filename':info['filename'],'source':info['source'],'score':info['score'],
                'source_title':info['source_title'],'image_url':info['url'],'error':info['error']}
        results.append(result)
        print('   '+('OK — '+info['source'] if info['filename'] else 'Not found — review later'),flush=True)
        if token:time.sleep(1.05)
        if i % 5==0:write_report(results)
    write_report(results)
    zip_path=ROOT/'Vinyl_Covers_{}_PNG.zip'.format(len(rows))
    with zipfile.ZipFile(zip_path,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for path in sorted(OUT.iterdir()):
            if path.is_file():z.write(path,arcname=path.name)
    count=sum(bool(r['filename']) for r in results)
    exact=sum(r['source'].startswith('Discogs') for r in results)
    print('\nDONE: {} of {} images saved ({} sourced from release-specific Discogs pages).'.format(count,len(rows),exact))
    print('ZIP: '+str(zip_path))
    print('Open Vinyl_Covers_PNG/VERIFY_COVERS.html to review artwork.')
    if count<len(rows):print('Check Vinyl_Covers_PNG/UNMATCHED.txt for missing images.')
    print('Press Enter to finish.')
    try:input()
    except EOFError:pass

if __name__=='__main__':run()
