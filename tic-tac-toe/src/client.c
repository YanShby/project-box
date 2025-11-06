#include "client.h"

/**
 * @brief 从服务器接收3个字符的消息
 * @param sockfd 套接字文件描述符
 * @param msg 存储接收到消息的缓冲区，至少需要4个字节（3个字符+null终止符）
 * @details 清空缓冲区后读取3个字符，如果读取失败则调用error函数退出程序
 */
void recv_msg(int sockfd, char *msg)
{
    memset(msg, 0, 4);  // 清空缓冲区，为null终止符留出空间
    int n = read(sockfd, msg, 3);  // 读取3个字符
    
    if (n < 0 || n != 3)  // 检查读取是否成功且读取了正确的字节数
        error("ERROR reading message from server socket.");
}

/**
 * @brief 从服务器接收整数消息
 * @param sockfd 套接字文件描述符
 * @return 接收到的整数值
 * @details 读取一个整数，如果读取失败则调用error函数退出程序
 */
int recv_int(int sockfd)
{
    int msg = 0;  // 初始化接收缓冲区
    int n = read(sockfd, &msg, sizeof(int));  // 读取整数
    
    if (n < 0 || n != sizeof(int))  // 检查读取是否成功且读取了正确的字节数
        error("ERROR reading int from server socket");
    
    return msg;  // 返回接收到的整数
}

/**
 * @brief 向服务器发送整数消息
 * @param sockfd 套接字文件描述符
 * @param msg 要发送的整数值
 * @details 发送一个整数到服务器，如果发送失败则调用error函数退出程序
 */
void write_server_int(int sockfd, int msg)
{
    int n = write(sockfd, &msg, sizeof(int));  // 发送整数
    if (n < 0)  // 检查发送是否成功
        error("ERROR writing int to server socket");
}

/**
 * @brief 错误处理函数
 * @param msg 错误信息
 * @details 打印错误信息和系统错误，然后退出程序
 */
void error(const char *msg)
{
    perror(msg);  // 打印系统错误信息
    printf("Either the server shut down or the other player disconnected.\nGame over.\n");
    exit(0);  // 退出程序
}

/**
 * @brief 连接到服务器
 * @param hostname 服务器主机名
 * @param portno 服务器端口号
 * @return 连接成功的套接字文件描述符
 * @details 创建套接字，解析主机名，设置服务器地址结构，然后连接到服务器
 */
int connect_to_server(char *hostname, int portno)
{
    // 创建套接字，使用IPv4和TCP协议
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    
    if (sockfd < 0)  // 检查套接字创建是否成功
        error("ERROR opening socket for server.");
    
    // 解析主机名
    struct hostent *server = gethostbyname(hostname);  // 主机信息
    if (server == NULL) {  // 检查主机名解析是否成功
        fprintf(stderr,"ERROR, no such host\n");
        exit(0);
    }
    
    struct sockaddr_in serv_addr;  // 服务器地址结构
    memset(&serv_addr, 0, sizeof(serv_addr));  // 清空服务器地址结构
    
    serv_addr.sin_family = AF_INET;  // 设置地址族为IPv4
    serv_addr.sin_port = htons(portno);  // 将端口号从主机字节序转换为网络字节序
    // 复制主机地址到服务器地址结构
    memmove(server->h_addr, &serv_addr.sin_addr.s_addr, server->h_length);

    // 连接到服务器
    if (connect(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0)
        error("ERROR connecting to server");

    return sockfd;  // 返回套接字文件描述符
}

/**
 * @brief 绘制棋盘
 * @param board 3x3的棋盘数组
 * @details 以格式化方式打印当前棋盘状态
 */
void draw_board(char board[][3])
{
    // 打印棋盘的每一行，使用分隔符分隔
    printf(" %c | %c | %c \n", board[0][0], board[0][1], board[0][2]);
    printf("-----------\n");
    printf(" %c | %c | %c \n", board[1][0], board[1][1], board[1][2]);
    printf("-----------\n");
    printf(" %c | %c | %c \n", board[2][0], board[2][1], board[2][2]);
}

/**
 * @brief 处理玩家回合，获取用户输入并发送到服务器
 * @param sockfd 套接字文件描述符
 * @details 提示用户输入，验证输入的有效性，然后将移动位置发送到服务器
 */
void take_turn(int sockfd)
{
    char buffer[10];  // 输入缓冲区
    
    while (1) {  // 循环直到获得有效输入
        printf("Enter 0-8 to make a move, or 9 for number of active players: ");
        fgets(buffer, 10, stdin);  // 读取用户输入
        int move = buffer[0] - '0';  // 将字符转换为整数
        if (move <= 9 && move >= 0){  // 检查输入是否在有效范围内
            printf("\n");
            write_server_int(sockfd, move);  // 发送移动位置到服务器
            break;
        }
        else
            printf("\nInvalid input. Try again.\n");  // 提示重新输入
    }
}

/**
 * @brief 更新棋盘状态
 * @param sockfd 套接字文件描述符
 * @param board 3x3的棋盘数组
 * @details 接收玩家ID和移动位置，然后更新棋盘
 */
void get_update(int sockfd, char board[][3])
{
    int player_id = recv_int(sockfd);  // 接收玩家ID
    int move = recv_int(sockfd);  // 接收移动位置
    // 根据玩家ID和移动位置更新棋盘（ID=1为'X'，ID=0为'O'）
    board[move/3][move%3] = player_id ? 'X' : 'O';
}

/**
 * @brief 主函数，客户端程序入口
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return 程序退出状态
 * @details 连接到服务器，等待游戏开始，然后进入游戏主循环，处理各种游戏状态和消息
 */
int main(int argc, char *argv[])
{
    // 检查命令行参数是否正确
    if (argc < 3) {
        fprintf(stderr,"usage %s hostname port\n", argv[0]);
        exit(0);
    }

    // 连接到服务器
    int sockfd = connect_to_server(argv[1], atoi(argv[2]));
    // 接收玩家ID
    int id = recv_int(sockfd);
    char msg[4];  // 消息缓冲区
    // 初始化空棋盘
    char board[3][3] = { {' ', ' ', ' '},
                         {' ', ' ', ' '},
                         {' ', ' ', ' '} };

    printf("Tic-Tac-Toe\n------------\n");

    // 等待游戏开始
    do {
        recv_msg(sockfd, msg);
        if (!strcmp(msg, "HLD"))  // 如果收到保持连接消息
            printf("Waiting for a second player...\n");
    } while (strcmp(msg, "SRT"));  // 直到收到开始游戏消息

    printf("Game on!\n");
    printf("You are %c's\n", id ? 'X' : 'O');  // 显示玩家符号
    draw_board(board);  // 绘制初始棋盘

    // 游戏主循环
    while(1) {
        recv_msg(sockfd, msg);  // 接收服务器消息

        if (!strcmp(msg, "TRN")) {  // 轮到玩家行动
            printf("Your move...\n");
            take_turn(sockfd);
        }
        else if (!strcmp(msg, "INV")) {  // 无效移动
            printf("That position has already been played. Try again.\n");
        }
        else if (!strcmp(msg, "CNT")) {  // 请求玩家数量
            int num_players = recv_int(sockfd);
            printf("There are currently %d active players.\n", num_players);
        }
        else if (!strcmp(msg, "UPD")) {  // 更新棋盘
            get_update(sockfd, board);
            draw_board(board);
        }
        else if (!strcmp(msg, "WAT")) {  // 等待对手
            printf("Waiting for other players move...\n");
        }
        else if (!strcmp(msg, "WIN")) {  // 玩家获胜
            printf("You win!\n");
            break;
        }
        else if (!strcmp(msg, "LSE")) {  // 玩家失败
            printf("You lost.\n");
            break;
        }
        else if (!strcmp(msg, "DRW")) {  // 平局
            printf("Draw.\n");
            break;
        }
        else  // 未知消息
            error("Unknown message.");
    }
    
    printf("Game over.\n");
    close(sockfd);  // 关闭套接字
    return 0;  // 退出程序
}
