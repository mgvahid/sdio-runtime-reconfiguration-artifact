# Build and source metadata

Metadata was captured immediately before creating the artifact folder so that
git_status_short.txt does not contain a self-referential untracked
sdio-jsa-artifact entry.

- git_head.txt: repository HEAD.
- git_describe.txt: tag/dirty description.
- git_status_short.txt: complete short working-tree status at capture time.
- captured_at.txt: local ISO-8601 capture time.
- current_build_sha256s.txt: hashes of the recovered external build files at
  capture time.
- binary_identity_limitation.md: required interpretation boundary.
