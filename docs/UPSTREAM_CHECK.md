## Nightly check of upstream

The workflow *upstream check* looks every night for new commits in [nzbgetcom/nzbget](https://github.com/nzbgetcom/nzbget). If there are any, it merges them with `develop` of this fork for a test, builds the program and runs all tests, also those of the [web-interface](WEBUI_TESTING.md). **Nothing is merged or pushed**, it only tells what would happen.

| Result | Meaning |
|---|---|
| ✅ green, "Nothing new in upstream" | Nothing to do |
| ✅ green with a list of commits | They can be merged, all tests work |
| 🔴 red | There is a conflict (the files are listed), or a test does not work. GitHub sends a mail for failed runs |

The list of commits is in the summary of the run: *Actions → upstream check → the newest run*. It can also be started there by hand with *Run workflow*. The same state is only tested once.

It is tested on Linux only. The pull request for the sync tests Windows too.
