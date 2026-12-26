import json, subprocess, sys, tempfile, unittest
from pathlib import Path
HERE=Path(__file__).resolve().parent; TOOL=HERE.parent/"hv_watch.py"
sys.path.insert(0,str(HERE.parent)); import hv_watch
def load(n): return json.loads((HERE/"fixtures"/n).read_text())
class Classify(unittest.TestCase):
 def test_historical_no_trigger(self):
  r,t,w=hv_watch.evaluate(load("hv-historical.json"),{"known":[],"acknowledged":[]})
  self.assertEqual(t,[]); self.assertTrue(w)
  by={x["source"]:x for x in r}
  self.assertEqual(by["elnino"]["fw_1440"],"negated")
  self.assertEqual(by["kstuff-ng"]["verdict"],"watch")
 def test_synthetic_trigger_and_range(self):
  r,t,w=hv_watch.evaluate(load("hv-synthetic.json"),{"known":[],"acknowledged":[]})
  ids={x["id"] for x in t}; self.assertEqual(ids,{"release:synthetic-trigger","release:synthetic-range"})
 def test_tier_b_never_triggers(self):
  r,t,w=hv_watch.evaluate([x for x in load("hv-synthetic.json") if x["tier"].startswith("B")],{"known":[],"acknowledged":[]})
  self.assertEqual(t,[]); self.assertEqual(len(w),1)
 def test_patched_negated_no_trigger(self):
  v,fw,_=hv_watch.classify("Hypervisor exploit patched on 14.40; not working on 14.40.","A-primary")
  self.assertNotEqual(v,"trigger"); self.assertEqual(fw,"negated")
 def test_wildcard_watch_only(self):
  v,fw,_=hv_watch.classify("Hypervisor research for 14.xx firmware.","A-primary")
  self.assertEqual((v,fw),("watch","wildcard"))
 def test_dedupe_acknowledged(self):
  items=load("hv-synthetic.json"); fp=hv_watch.fingerprint(items[0]["source"],items[0]["id"],items[0]["title"])
  r,t,w=hv_watch.evaluate(items,{"known":[],"acknowledged":[fp]})
  self.assertNotIn("release:synthetic-trigger",{x["id"] for x in t})
  self.assertTrue(r[0]["duplicate"])
 def test_identity_historical_no_trigger(self):
  r,t,w=hv_watch.evaluate(load("hv-identity-historical.json"),{"known":[],"acknowledged":[]})
  self.assertEqual(t,[])
  by={x["id"]:x for x in r}
  self.assertEqual(by["record:mewx-package"]["identity_applicability"],"negated")
  self.assertEqual(by["commit:elnino-kernel"]["identity_verdict"],"none")
  self.assertEqual(by["tree:fenix-offsets"]["identity_verdict"],"none")
  self.assertEqual(by["record:nearby-identity"]["identity_applicability"],"nearby")
 def test_identity_synthetic_exact_only_triggers(self):
  r,t,w=hv_watch.evaluate(load("hv-identity-synthetic.json"),{"known":[],"acknowledged":[]})
  self.assertEqual({x["id"] for x in t},{"release:identity-exact","release:identity-mapping"})
  by={x["id"]:x for x in r}
  self.assertEqual(by["page:identity-tier-b"]["verdict"],"watch")
  self.assertEqual(by["release:identity-wildcard"]["identity_applicability"],"wildcard")
  self.assertEqual(by["release:identity-range"]["identity_applicability"],"range")
  self.assertEqual(by["release:package-only"]["identity_verdict"],"none")
  self.assertTrue(all(x["category"]=="identity" for x in t))
 def test_identity_unknown_and_official_change(self):
  v,a,_=hv_watch.classify_identity("Official technical disclosure identifies hypervisor changes between firmware generations, including firmware 14.40.","A-primary")
  self.assertEqual((v,a),("trigger","exact-14.40"))
  v,a,_=hv_watch.classify_identity("Hypervisor build identity for firmware 14.40 is unknown.","A-primary")
  self.assertEqual((v,a),("watch","negated"))
 def test_registry(self):
  reg=json.loads((HERE.parent/"hv_sources.json").read_text())
  self.assertEqual(reg["target"]["firmware"],"14.40")
  self.assertTrue(all(s["url"].startswith("https://") for s in reg["sources"]))
  self.assertTrue(any(s["tier"].startswith("A") for s in reg["sources"]))
  ids={s["id"] for s in reg["sources"]}
  self.assertTrue({"kstuff-ng-14xx","psdevwiki-hypervisor","mewx-firmware-list"} <= ids)
  self.assertIn("kernel build identifiers/offsets",reg["identity_watch"]["never_counts"])
 def test_cli_offline_exit_codes(self):
  with tempfile.TemporaryDirectory() as td:
   state=Path(td)/"state.json"; state.write_text('{"known":[],"acknowledged":[]}')
   p=subprocess.run([sys.executable,str(TOOL),"--from-file",str(HERE/"fixtures"/"hv-synthetic.json"),"--state",str(state),"--json"],capture_output=True,text=True)
   self.assertEqual(p.returncode,2); out=json.loads(p.stdout)
   self.assertFalse(out["baseline_modified"]); self.assertEqual(out["target_firmware"],"14.40")
   p=subprocess.run([sys.executable,str(TOOL),"--from-file",str(HERE/"fixtures"/"hv-historical.json"),"--state",str(state)],capture_output=True,text=True)
   self.assertIn(p.returncode,(0,3))
 def test_record_dedupes_second_run(self):
  with tempfile.TemporaryDirectory() as td:
   state=Path(td)/"state.json"; state.write_text('{"known":[],"acknowledged":[]}')
   args=[sys.executable,str(TOOL),"--from-file",str(HERE/"fixtures"/"hv-synthetic.json"),"--state",str(state)]
   self.assertEqual(subprocess.run(args+["--record"],capture_output=True).returncode,2)
   self.assertEqual(subprocess.run(args,capture_output=True).returncode,0)
if __name__=="__main__": unittest.main()
