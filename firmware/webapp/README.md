# Webapp 

The webapp consits manly of two parts the `flatbuffers` so communicate with the backend and the `react app`. The web app is also integrated into the the build system [here](../main/CMakeLists.txt)

## Dependencies

`nodejs` at minimum version 14 is required  
`cmake`  
`ninja-build`  
`bun`

## React 

The web-app is a `react app`. It is located in `./react-app` for more infos refer to the [`readme.md`](./react-app/README.md) in this directory. For fast build it uses [bun](https://bun.sh/).

## Flatbuffers

    There are some commands to build flatbuffers. To execute them be sure to be in the `webapp` directory.

### build flatbuffers

```bash
cmake -S flatbuffers-compiler -B build-flatc -G Ninja && cmake --build build-flatc
```

### export typescript types

```bash
./build-flatc/flatc -o ./react-app/src/types/flatbuffers --ts --ts-no-import-ext --gen-all message-definitions/all.fbs
```

### do both

```bash
cmake -S flatbuffers-compiler -B build-flatc -G Ninja && cmake --build build-flatc &&
./build-flatc/flatc -o ./webapp-2.0/src/types/flatbuffers --ts --ts-no-import-ext --gen-all message-definitions/all.fbs && echo "Done"
```
