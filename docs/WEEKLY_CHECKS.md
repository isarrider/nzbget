## Weekly checks

The workflow *weekly checks* looks every Sunday for two kinds of mistakes that normal tests do not see, because mostly nothing happens and only sometimes the program crashes or shows a wrong number.

| Job | Finds | With |
|---|---|---|
| **memory** | Memory that is used after it was freed or beyond its end, calculations without a defined result | Unit tests, all tests of the [web-interface](WEBUI_TESTING.md), 5 minutes of load |
| **threads** | Values that one thread changes while another one reads them | 10 minutes of load |

*Load* is `tests/webui/load.py`: downloads, questions of the API, changes and reloads, all at the same time.

If something is found, the run is 🔴 red and GitHub sends a mail. The report with the lines of the source is at the end of the step. The workflow can also be started by hand: *Actions → weekly checks → Run workflow*, also for another branch.

### At home

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DUSE_SANITIZERS=thread
cmake --build build --target nzbget
python3 tests/webui/load.py build/nzbget 300
```

For the job *memory* use `-DUSE_SANITIZERS=address,undefined`. With GCC the build does not work, take Clang.

### Known reports

The checker for threads sometimes complains about a thread object that is deleted right after its thread has ended. The order there is right, and it only comes after thousands of threads. This report is ignored in the list `KNOWN` of `load.py`, every other one counts.
