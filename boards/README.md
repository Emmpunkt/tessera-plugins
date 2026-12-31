# Community boards

One file per board, each kept up by its maker in a repository of their own. The Tessera app shows them under Plugins >
Boards and, below Tessera's own boards, in New screen. How to add yours, and what is checked:
[docs/BOARDS.md](../docs/BOARDS.md).

```yaml
# boards/<id>.yaml, named after the id in tessera-board.yaml
repo: https://github.com/someone/tessera-board-proto4
path: .                  # the folder with tessera-board.yaml
maintainer: someone      # the owner of the repository, who opens the pull request
# ref: v0.2              # only to hold the list at one release; without it the list follows the newest
```
