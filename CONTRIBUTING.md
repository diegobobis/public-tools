# Contributing

Start with a reproducible issue or a focused pull request. Discuss new features before making a large change.

1. Build the affected tool on macOS with Xcode Command Line Tools.
2. Run its existing tests, then `bash scripts/test-all.sh` when changing shared dependencies.
3. Describe the trigger, observed result and expected result. Include the versions and hardware used.
4. Add a regression test for behavior changes and update the relevant README.
5. Keep dependency notices and license boundaries intact. Only submit material you have the right to contribute.

Do not include credentials, client compositions, recordings, private camera footage or production show data. Use synthetic fixtures. Clearly separate automated host tests from actual Arena validation and performance measurements.

Please keep discussions respectful and focused on reproducible technical work. Small, well-explained fixes and documentation improvements are welcome. Maintainer availability and release dates are not guaranteed.
