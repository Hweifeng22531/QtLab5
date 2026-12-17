# QtLab5 —— Qt 多线程多用户聊天室

Qt 应用程序开发 实验四（多线程程序设计）。

## 工程结构

```
QtLab5.pro                 subdirs 根工程
ChatClient/                客户端（QTcpSocket 封装 + 堆叠页界面）
ChatServer/ChatServer/     服务器（QTcpServer + 每连接一个线程）
```

## 功能

- 基于 QTcpServer / QTcpSocket 的客户机-服务器模型，端口 1967
- 登录、广播消息、在线用户列表（自己带 `*`）、退出通知
- 每个连接一个 `ServerWorker`，`moveToThread` 到独立 `QThread`
- `QMutex` 保护客户端表；`QSemaphore` 实现日志生产者-消费者，写 `server.log`
- 连接失败 / 服务器断开有提示；重复断线去重，异常退出不崩溃
- 输入框按回车发送

## 协议（QDataStream::Qt_5_12，每帧一个 QByteArray 的 JSON）

| 方向 | 报文 |
|---|---|
| C→S | `{"type":"login","text":"昵称"}` |
| C→S | `{"type":"message","text":"内容"}` |
| S→C | `{"type":"newuser","username":"..."}` |
| S→C | `{"type":"userlist","userlist":["a","b"]}` |
| S→C | `{"type":"message","sender":"a","text":"内容"}` |
| S→C | `{"type":"remove","username":"..."}` |

## 运行

1. 运行 `ChatServer`，点“启动服务器”；
2. 运行多个 `ChatClient`（或双击 `启动客户端.bat`），填 `127.0.0.1` 与不同昵称，点“连接服务器”。
