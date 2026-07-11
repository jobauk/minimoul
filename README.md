To install:

```sh
curl -fsSL https://raw.githubusercontent.com/jobauk/minimoul/refs/heads/main/install.sh | sh
```

Then navigate to your project directory and run one of the following commands:

```sh
# This will infer the current module (C00 - C13) from your cwd and test every exercise in said module
minimoul
```

```sh
# This will test every exercise in C08
minimoul -C08
```

```sh
# This will test only ex01 from the current module
minimoul ex01
```

```sh
# Combine options
minimoul -C08 ex01
```
