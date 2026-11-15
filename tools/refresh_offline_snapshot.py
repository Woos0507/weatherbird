"""Fetch on the COMPUTER, then embed a key-free API snapshot in the C3 sketch."""
import argparse
import concurrent.futures
from datetime import datetime, timedelta
import json
import os
from pathlib import Path
import sys
from zoneinfo import ZoneInfo
import requests

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / 'outputs/메이커톤/WeatherBird_Offline_C3'

def items(path, params, key):
    response = requests.get('https://apis.data.go.kr/' + path,
                            params={'serviceKey': key, **params}, timeout=20)
    if response.status_code != 200:
        raise ValueError('HTTP status ' + str(response.status_code))
    data = response.json()['response']
    if str(data['header']['resultCode']) not in ('0', '00'):
        raise ValueError('API resultCode ' + str(data['header']['resultCode']))
    result = data['body']['items']
    return result['item'] if isinstance(result, dict) else result

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--key-file', type=Path)
    args = parser.parse_args()
    key = args.key_file.read_text().strip() if args.key_file else os.environ.get('WEATHERBIRD_API_KEY', '')
    if not key:
        raise ValueError('Set WEATHERBIRD_API_KEY or pass --key-file (never commit the key).')
    now = datetime.now(ZoneInfo('Asia/Seoul'))
    base = now - timedelta(minutes=45)
    weather_params = dict(pageNo=1, numOfRows=1000, dataType='JSON',
                          base_date=base.strftime('%Y%m%d'), base_time=base.strftime('%H')+'30', nx=59, ny=74)
    air_params = dict(returnType='json', pageNo=1, numOfRows=1, dataTerm='DAILY', ver='1.3', stationName='운암동')
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
        w = pool.submit(items, '1360000/VilageFcstInfoService_2.0/getUltraSrtFcst', weather_params, key)
        a = pool.submit(items, 'B552584/ArpltnInforInqireSvc/getMsrstnAcctoRltmMesureDnsty', air_params, key)
        weather, air = w.result(), a.result()
    slots = sorted({r['fcstDate']+r['fcstTime'] for r in weather
                    if r['fcstDate']+r['fcstTime'] >= now.strftime('%Y%m%d%H%M')})
    if not slots or not air:
        raise ValueError('No forecast or air observation')
    slot = slots[0]
    values = {r['category']: r['fcstValue'] for r in weather if r['fcstDate']+r['fcstTime']==slot}
    temp = round(float(values['T1H'])*10)
    sky, pty = int(values['SKY']), int(values['PTY'])
    if not -800 <= temp <= 700 or sky not in (1,3,4) or not 0 <= pty <= 7:
        raise ValueError('Invalid weather values')
    def pollutant(field):
        raw = str(air[0].get(field, '')).strip()
        if raw in ('', '-', 'None'):
            return -1
        value = int(raw)
        if not 0 <= value <= 10000:
            raise ValueError('Invalid pollutant value')
        return value
    snapshot = dict(region='광주광역시 북구 임동', grid=dict(nx=59, ny=74),
                    air_station='운암동', fetched_at_kst=now.strftime('%Y-%m-%d %H:%M KST'),
                    forecast_kst=datetime.strptime(slot,'%Y%m%d%H%M').strftime('%Y-%m-%d %H:%M'),
                    air_observed_kst=air[0]['dataTime'], temperature_tenths_c=temp,
                    sky=sky, precipitation_type=pty, pm10=pollutant('pm10Value'), pm25=pollutant('pm25Value'),
                    weather_request=weather_params, air_request=air_params,
                    source='KMA ultra short forecast / AirKorea station measurement',
                    weather_items=weather, air_item=air[0])
    q = lambda s: json.dumps(s, ensure_ascii=False)
    header = '''#pragma once
// Generated from real API responses on the computer. No keys, network or clock needed on C3.
namespace Snapshot {
'''
    for name, field in [('FETCHED_KST','fetched_at_kst'),('FORECAST_KST','forecast_kst'),('AIR_OBSERVED_KST','air_observed_kst')]:
        header += f'constexpr char {name}[] = {q(snapshot[field])};\n'
    for name, field in [('TEMP10','temperature_tenths_c'),('SKY','sky'),('PTY','precipitation_type'),('PM10','pm10'),('PM25','pm25')]:
        header += f'constexpr int {name} = {snapshot[field]};\n'
    header += '}\n'
    DEST.mkdir(parents=True, exist_ok=True)
    (DEST/'snapshot.json').write_text(json.dumps(snapshot, ensure_ascii=False, indent=2)+'\n')
    (DEST/'Snapshot.h').write_text(header)
    print(json.dumps({k:v for k,v in snapshot.items() if k not in ('weather_items','air_item','weather_request','air_request')},ensure_ascii=False,indent=2))

if __name__ == '__main__':
    try:
        main()
    except Exception as exc:
        # requests exceptions may embed the full URL with serviceKey; never print them.
        print('Snapshot update failed ('+type(exc).__name__+'). Previous files are kept when fetch fails.', file=sys.stderr)
        sys.exit(1)
