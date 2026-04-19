# Polyfill

The project is created as an exercise and implements a simple algorithm for breaking an image into segments based on the provided mask and filling the created segments with the most commont color for such segment.

There is an optional python prototype that lives in the `scripts` directory. Needs `uv` to run (or can be run regularly with python but you need to install the dependencies and init the venv yourself). To run the python script use:

```bash
time uv run polyfill.py
```

The C++ code is in `src` directory.

## Build

### Prerequisits

The project uses Conan 2 package manager, so make sure Conan is installed and is invokable, e.g.:
```
$ pip install conan

$ conan --version
Conan version 2.24.0
```

If build fails with conan profile related issue, try:
```
conan profile detect --force
```

Python part uses `uv`, you can install it like [this](https://docs.astral.sh/uv/getting-started/installation/#standalone-installer) if you want to ckeck it out.

```
time uv run polyfill.py  
```

Or use venv, install dependencies and run as regular python script.

### Build Process

Simply run these commands:

```
cmake --preset release
cmake --build --preset release
```
