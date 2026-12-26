# Testing

Local (Muse VM, 2026-12-26): make test passed, make run passed.
CI workflow prepared but GitHub App lacks workflow-write (403); add .github/workflows/ci.yml manually or grant permission. Workflow: checkout, make -C homebrew/starter test, make -C homebrew/starter run.
Mini PS4: no remote access (SSH/Tailscale off by design). Physical test only:
  git clone https://github.com/coder123456788/PS5-Linux-14.40.git
  make -C PS5-Linux-14.40/homebrew/starter test
Not yet run on Mini PS4. PS5 14.40 untouched.
