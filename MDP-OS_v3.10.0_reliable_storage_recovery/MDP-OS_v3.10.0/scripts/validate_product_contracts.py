"""Validate all product contracts without claiming device qualification."""
import csv
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def validate():
    data=json.loads((ROOT/'docs/products/product_contracts_v1.json').read_text(encoding='utf-8'))
    catalog=list(csv.DictReader((ROOT/'docs/architecture/PRODUCT_REGISTER_V1.csv').open(encoding='utf-8-sig')))
    expected={r['product_id'] for r in catalog};rows=data['products'];ids=[r['product_id'] for r in rows]
    if data['schema']!=1 or len(rows)!=78 or len(set(ids))!=78 or set(ids)!=expected:raise ValueError('Contract IDs/schema do not match the 78-product catalogue')
    for row in rows:
        if not row['requirements'] or len(row['requirements'])>32:raise ValueError(row['product_id']+': invalid requirement count')
        roles=[r['role'] for r in row['requirements']]
        if len(roles)!=len(set(roles)) or any(not x or len(x)>=48 for x in roles):raise ValueError(row['product_id']+': invalid/duplicate roles')
        if row['specifications_complete']:
            if not row['board_id'] or not row['pipeline_id'] or not isinstance(row['minimum_ram_bytes'],int):raise ValueError(row['product_id']+': missing board/pipeline/resources')
            for r in row['requirements']:
                if not r['unit'] or not r['driver_id'] or not isinstance(r['channels'],int) or r['channels']<1 or not isinstance(r['maximum_age_ms'],int) or r['maximum_age_ms']<1 or not isinstance(r['minimum_rate_hz'],int):raise ValueError(row['product_id']+': incomplete numerical/driver contract')
    print(f'PASS: {len(rows)} unique product contracts; {sum(bool(r["specifications_complete"]) for r in rows)} marked specifications complete. This is schema coverage, not hardware compatibility.')
if __name__=='__main__':validate()
