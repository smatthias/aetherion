import json
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
fixture = root / 'scenarios/fixtures/fire/runner-result.json'
expected = (fixture.parent / 'replay.txt').read_text()
args = [sys.executable, str(root / 'tools/normalize_fire.py'), str(fixture),
        '--grid-key', 'synthetic-replay-fixture', '--nx', '3', '--ny', '2', '--ignition', '0', '0']
result = subprocess.run(args, capture_output=True, text=True, check=True)
assert result.stdout == expected
with tempfile.TemporaryDirectory() as temp:
    path = Path(temp) / 'invalid.json'
    args[2] = str(path)
    for case in range(5):
        data = json.loads(fixture.read_text())
        if case == 0:
            data['grid_key'] = 'wrong-grid'
        elif case == 1:
            data['frames'][1]['active_cells'] = [[0,0]]
        elif case == 2:
            data['frames'][0]['burned_cells'][1] = [3,0]
        elif case == 3:
            data['frames'][0]['active_count'] = True
        else:
            data['metrics']['completed_steps'] = 1
        path.write_text(json.dumps(data))
        result = subprocess.run(args, capture_output=True, text=True)
        assert result.returncode == 2 and not result.stdout
print('synthetic runner-format normalization parity and five rejection cases passed')
