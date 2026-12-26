import json,sys,pathlib
p=pathlib.Path(__file__).with_name("evidence-matrix.json")
d=json.loads(p.read_text())
assert d["firmware"]=="14.40" and d["linux_boot"] is False and d["hv_escape"] is False
assert sorted(x["rank"] for x in d["directions"])==[1,2,3]
assert [x for x in d["directions"] if x["kill_met"]][0]["id"]==3
print("evidence matrix OK")
