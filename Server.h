#ifndef SERVER_H
#define SERVER_H

#define SERVER_DEFAULT_PORT 8080

// server_run_with_options 的选项位
#define SERVER_OPTION_OPEN_BROWSER 0x1u   // 监听成功后自动用默认浏览器打开首页
#define SERVER_OPTION_PORT_FALLBACK 0x2u  // 端口被占用时依次尝试后续端口（最多 20 个）

// 以 HTTP 服务模式运行，托管 web/ 目录并提供 /api/* 接口。
// 返回 0 表示正常结束，非 0 表示启动失败。
int server_run(int port);

// 与 server_run 相同，可通过 options 打开自动开浏览器、端口回退等选项。
// 实际监听成功后，监听的端口会打印在控制台。
int server_run_with_options(int port, unsigned int options);

#endif
