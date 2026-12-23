#!/usr/bin/env python3
"""Fetch the exact Discogs releases in a collection CSV for Vinyl Light Studio.
Usage: python3 discogs_release_export.py collection.csv
Output: discogs_release_data.json.
"""
import csv
import json
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path


def main():
    if len(sys.argv) != 2:
        raise SystemExit('Usage: python3 discogs_release_export.py collection.csv')
    source = Path(sys.argv[1])
    with source.open(encoding='utf-8-sig', newline='') as f:
        rows = list(csv.DictReader(f))
    if not rows or any(not row.get('release_id', '').isdigit() for row in rows):
        raise SystemExit('CSV needs a numeric release_id for every row.')
    output = Path('discogs_release_data.json')
    data = {'source': 'Discogs release API', 'releases': [], 'errors': []}
    for i, row in enumerate(rows, 1):
        release_id = row['release_id']
        url = f'https://api.discogs.com/releases/{release_id}'
        request = urllib.request.Request(url, headers={
            'User-Agent': 'VinylLightStudioTracklistResearch/1.0',
            'Accept': 'application/json',
        })
        for attempt in range(5):
            try:
                with urllib.request.urlopen(request, timeout=30) as response:
                    release = json.load(response)
                data['releases'].append({
                    'release_id': release_id,
                    'collection_artist': row['Artist'],
                    'collection_title': row['Title'],
                    'discogs_title': release.get('title'),
                    'discogs_uri': release.get('uri'),
                    'formats': release.get('formats', []),
                    'tracklist': release.get('tracklist', []),
                    'notes': release.get('notes', ''),
                })
                print(f'{i}/{len(rows)} {row["Artist"]} - {row["Title"]}: downloaded', flush=True)
                break
            except urllib.error.HTTPError as error:
                if error.code == 429 and attempt < 4:
                    delay = max(int(error.headers.get('Retry-After', 60)), 10)
                    print(f'Rate limited; waiting {delay}s...', flush=True)
                    time.sleep(delay)
                    continue
                data['errors'].append({'release_id': release_id, 'error': f'HTTP {error.code}'})
                print(f'{i}/{len(rows)} {release_id}: HTTP {error.code}', flush=True)
                break
            except (urllib.error.URLError, TimeoutError, ValueError) as error:
                if attempt < 4:
                    time.sleep(5 * (attempt + 1))
                    continue
                data['errors'].append({'release_id': release_id, 'error': str(error)})
                print(f'{i}/{len(rows)} {release_id}: {error}', flush=True)
        output.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding='utf-8')
        time.sleep(2.5)  # Remain below the public API's unauthenticated request rate.
    print(f'Done: {len(data["releases"])} releases, {len(data["errors"])} errors. File: {output.resolve()}')


if __name__ == '__main__':
    main()
