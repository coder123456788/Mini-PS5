# Research corpus indexer

Safe static analysis over local public-research documents. No network,
no execution of corpus content, no claim upgrading (unknown stays
unknown).

```sh
python3 tools/research-corpus/corpus_index.py --summary docs/ps5
python3 -m unittest discover -s tools/research-corpus/tests
```

Output: per-document SHA-256, URLs, and claims (firmwares,
capabilities, evidence tier from source wording, 14.40 flag).
