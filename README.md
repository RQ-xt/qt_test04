# Qt 实验4：多线程聊天室

Qt 应用程序开发课程实验四。subdirs 工程，包含服务端与客户端两个可执行程序。

## 目录

- `qt_test04.pro`：subdirs 工程入口
- `server/`：服务端（ChatServer.exe），QTcpServer + 线程池处理并发连接
- `client/`：客户端（ChatClient.exe），QTcpSocket + JSON 协议
- `common/`：客户端与服务端共用的 JSON 协议定义

## 构建

```bat
mkdir build
cd build
qmake ..\qt_test04.pro -spec win32-g++ "CONFIG+=release"
mingw32-make -j4
```

## 运行

```bat
server\release\ChatServer.exe
client\release\ChatClient.exe
```

服务端默认监听 8888，客户端连接 127.0.0.1:8888，输入昵称即可加入。
