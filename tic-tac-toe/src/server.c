#include "server.h"

// 全局变量：当前连接的玩家数量
int player_count = 0;
// 互斥锁，用于保护player_count的并发访问
pthread_mutex_t mutexcount;

/**
 * @brief 错误处理函数
 * @param msg 错误信息
 * @details 打印错误信息并退出线程
 */
void error(const char *msg)
{
    perror(msg);  // 打印系统错误信息
    pthread_exit(NULL);  // 退出当前线程
}

/**
 * @brief 向单个客户端发送整数消息
 * @param cli_sockfd 客户端套接字文件描述符
 * @param msg 要发送的整数值
 * @details 如果发送失败则调用error函数退出线程
 */
void write_client_int(int cli_sockfd, int msg)
{
    int n = write(cli_sockfd, &msg, sizeof(int));  // 发送整数
    if (n < 0)  // 检查发送是否成功
        error("ERROR writing int to client socket");
}

/**
 * @brief 向两个客户端发送相同的字符串消息
 * @param cli_sockfd 客户端套接字文件描述符数组（包含两个元素）
 * @param msg 要发送的消息字符串
 * @details 分别向两个客户端发送相同的消息
 */
void write_clients_msg(int *cli_sockfd, char *msg)
{
    write_client_msg(cli_sockfd[0], msg);  // 发送给第一个客户端
    write_client_msg(cli_sockfd[1], msg);  // 发送给第二个客户端
}

/**
 * @brief 向两个客户端发送相同的整数消息
 * @param cli_sockfd 客户端套接字文件描述符数组（包含两个元素）
 * @param msg 要发送的整数值
 * @details 分别向两个客户端发送相同的整数
 */
void write_clients_int(int *cli_sockfd, int msg)
{
    write_client_int(cli_sockfd[0], msg);  // 发送给第一个客户端
    write_client_int(cli_sockfd[1], msg);  // 发送给第二个客户端
}

/**
 * @brief 设置监听套接字
 * @param portno 服务器端口号
 * @return 监听套接字文件描述符
 * @details 创建套接字，设置地址信息，绑定到指定端口
 */
int setup_listener(int portno)
{
    int sockfd;  // 监听套接字文件描述符
    struct sockaddr_in serv_addr;  // 服务器地址结构

    // 创建套接字，使用IPv4和TCP协议
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)  // 检查套接字创建是否成功
        error("ERROR opening listener socket.");
    
    memset(&serv_addr, 0, sizeof(serv_addr));  // 清空服务器地址结构
    serv_addr.sin_family = AF_INET;  // 设置地址族为IPv4
    serv_addr.sin_addr.s_addr = INADDR_ANY;  // 监听所有网络接口
    serv_addr.sin_port = htons(portno);  // 将端口号从主机字节序转换为网络字节序

    // 将套接字绑定到指定地址和端口
    if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0)
        error("ERROR binding listener socket.");

    return sockfd;  // 返回监听套接字文件描述符
}

/**
 * @brief 从客户端接收整数消息
 * @param cli_sockfd 客户端套接字文件描述符
 * @return 接收到的整数值，如果接收失败则返回-1
 * @details 读取一个整数，如果读取失败则返回-1而不是终止程序
 */
int recv_int(int cli_sockfd)
{
    int msg = 0;  // 初始化接收缓冲区
    int n = read(cli_sockfd, &msg, sizeof(int));  // 读取整数
    
    if (n < 0 || n != sizeof(int))  // 检查读取是否成功
        return -1;  // 失败返回-1
    return msg;  // 成功返回接收到的整数
}

/**
 * @brief 向单个客户端发送字符串消息
 * @param cli_sockfd 客户端套接字文件描述符
 * @param msg 要发送的消息字符串
 * @details 如果发送失败则调用error函数退出线程
 */
void write_client_msg(int cli_sockfd, char *msg)
{
    int n = write(cli_sockfd, msg, strlen(msg));  // 发送字符串消息
    if (n < 0)  // 检查发送是否成功
        error("ERROR writing msg to client socket");
}

/**
 * @brief 获取两个客户端连接
 * @param lis_sockfd 监听套接字文件描述符
 * @param cli_sockfd 存储客户端套接字文件描述符的数组
 * @details 接受两个客户端连接，分配玩家ID，更新玩家计数，并向第一个玩家发送等待消息
 */
void get_clients(int lis_sockfd, int *cli_sockfd)
{
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;
    
    int num_conn = 0;  // 已连接的客户端数量
    while(num_conn < 2)  // 循环直到有两个客户端连接
    {
        // 监听连接请求，最多等待253-player_count个连接
        listen(lis_sockfd, 253 - player_count);
        memset(&cli_addr, 0, sizeof(cli_addr));  // 清空客户端地址结构
        clilen = sizeof(cli_addr);  // 客户端地址结构大小
    
        // 接受客户端连接
        cli_sockfd[num_conn] = accept(lis_sockfd, (struct sockaddr *) &cli_addr, &clilen);
    
        if (cli_sockfd[num_conn] < 0)  // 检查连接是否成功
            error("ERROR accepting a connection from a client.");
        
        // 向客户端发送其玩家ID（0或1）
        write(cli_sockfd[num_conn], &num_conn, sizeof(int));
        
        // 使用互斥锁保护player_count的并发访问
        pthread_mutex_lock(&mutexcount);
        player_count++;  // 增加玩家计数
        printf("Number of players is now %d.\n", player_count);
        pthread_mutex_unlock(&mutexcount);

        if (num_conn == 0) {  // 如果是第一个玩家
            write_client_msg(cli_sockfd[0],"HLD");  // 发送等待消息
        }

        num_conn++;  // 增加已连接客户端计数
    }
}

/**
 * @brief 获取玩家的移动
 * @param cli_sockfd 客户端套接字文件描述符
 * @return 玩家选择的位置（0-8）或特殊命令（9）或错误（-1）
 * @details 通知玩家轮到他行动，然后接收他的移动
 */
int get_player_move(int cli_sockfd)
{
    write_client_msg(cli_sockfd, "TRN");  // 发送"轮到你"消息
    return recv_int(cli_sockfd);  // 接收玩家的移动
}

/**
 * @brief 检查移动是否有效
 * @param board 当前棋盘状态
 * @param move 玩家选择的位置
 * @param player_id 玩家ID
 * @return 如果移动有效返回1，否则返回0
 * @details 检查位置是否为空或是否是请求玩家数量的命令（9）
 */
int check_move(char board[][3], int move, int player_id)
{
    // 移动为9（请求玩家数量）或位置为空时有效
    if ((move == 9) || (board[move/3][move%3] == ' ')) {
        return 1;
    }
    return 0;
}

/**
 * @brief 更新棋盘状态
 * @param board 棋盘数组
 * @param move 玩家选择的位置
 * @param player_id 玩家ID（0或1）
 * @details 根据玩家ID将相应的符号（'X'或'O'）放在指定位置
 */
void update_board(char board[][3], int move, int player_id)
{
    // 玩家ID为1时放置'X'，ID为0时放置'O'
    board[move/3][move%3] = player_id ? 'X' : 'O';
}

/**
 * @brief 在服务器端绘制棋盘
 * @param board 棋盘数组
 * @details 以格式化方式打印当前棋盘状态到服务器控制台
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
 * @brief 向两个客户端发送棋盘更新
 * @param cli_sockfd 客户端套接字文件描述符数组
 * @param move 玩家选择的位置
 * @param player_id 玩家ID
 * @details 发送更新消息，然后发送玩家ID和移动位置
 */
void send_update(int *cli_sockfd, int move, int player_id)
{
    write_clients_msg(cli_sockfd, "UPD");  // 发送更新消息
    write_clients_int(cli_sockfd, player_id);  // 发送玩家ID
    write_clients_int(cli_sockfd, move);  // 发送移动位置
}

/**
 * @brief 向客户端发送当前玩家数量
 * @param cli_sockfd 客户端套接字文件描述符
 * @details 发送计数消息，然后发送玩家数量
 */
void send_player_count(int cli_sockfd)
{
    write_client_msg(cli_sockfd, "CNT");  // 发送计数消息
    write_client_int(cli_sockfd, player_count);  // 发送玩家数量
}

/**
 * @brief 检查棋盘是否有获胜者
 * @param board 当前棋盘状态
 * @param last_move 最后一次移动的位置
 * @return 如果有获胜者返回1，否则返回0
 * @details 检查最后一次移动所在的行、列以及可能的对角线是否有三个相同的符号
 */
int check_board(char board[][3], int last_move)
{
    int row = last_move/3;  // 计算最后一次移动所在的行
    int col = last_move%3;  // 计算最后一次移动所在的列

    // 检查行是否有三个相同的符号
    if (board[row][0] == board[row][1] && board[row][1] == board[row][2]) {
        return 1;
    }
    // 检查列是否有三个相同的符号
    else if (board[0][col] == board[1][col] && board[1][col] == board[2][col]) {
        return 1;
    }
    // 检查对角线是否有三个相同的符号（只有在偶数位置才可能在对角线上）
    else if (!(last_move % 2)) {
        // 检查主对角线（左上到右下）
        if ((last_move == 0 || last_move == 4 || last_move == 8) &&
            (board[1][1] == board[0][0] && board[1][1] == board[2][2])) {
            return 1;
        }
        // 检查副对角线（右上到左下）
        if ((last_move == 2 || last_move == 4 || last_move == 6) &&
            (board[1][1] == board[0][2] && board[1][1] == board[2][0])) {
            return 1;
        }
    }
    return 0;  // 没有获胜者
}

/**
 * @brief 游戏主逻辑函数，在单独的线程中运行
 * @param thread_data 线程参数，包含两个客户端套接字文件描述符
 * @return 无返回值
 * @details 初始化棋盘，处理游戏循环，管理玩家轮换，验证移动，检查游戏状态
 */
void *run_game(void *thread_data)
{
    int *cli_sockfd = (int*)thread_data;  // 转换线程参数为套接字数组
    // 初始化空棋盘
    char board[3][3] = { {' ', ' ', ' '},
                         {' ', ' ', ' '},
                         {' ', ' ', ' '} };

    printf("Game on!\n");  // 记录游戏开始
    write_clients_msg(cli_sockfd, "SRT");  // 通知两个客户端游戏开始
    draw_board(board);  // 在服务器端绘制初始棋盘
    
    int prev_player_turn = 1;  // 上一个玩家的轮次（初始为1，确保第一个玩家是0）
    int player_turn = 0;  // 当前玩家ID（0或1）
    int game_over = 0;  // 游戏是否结束
    int turn_count = 0;  // 当前回合数

    while(!game_over) {  // 游戏主循环
        // 如果轮到新玩家，通知另一个玩家等待
        if (prev_player_turn != player_turn)
            write_client_msg(cli_sockfd[(player_turn + 1) % 2], "WAT");

        int valid = 0;  // 移动是否有效
        int move = 0;  // 玩家的移动
        while(!valid) {  // 循环直到获得有效移动
            move = get_player_move(cli_sockfd[player_turn]);
            if (move == -1) break;  // 如果客户端断开连接，跳出循环
            printf("Player %d played position %d\n", player_turn, move);  // 记录玩家移动
                
            valid = check_move(board, move, player_turn);  // 检查移动是否有效
            if (!valid) {  // 如果移动无效
                printf("Move was invalid. Let's try this again...\n");  // 记录无效移动
                write_client_msg(cli_sockfd[player_turn], "INV");  // 通知玩家移动无效
            }
        }

        if (move == -1) {  // 如果客户端断开连接
            printf("Player disconnected.\n");  // 记录断开连接
            break;  // 跳出游戏循环
        }
        else if (move == 9) {  // 如果玩家请求查看玩家数量
            prev_player_turn = player_turn;  // 更新上一个玩家
            send_player_count(cli_sockfd[player_turn]);  // 发送玩家数量
        }
        else {  // 正常移动
            update_board(board, move, player_turn);  // 更新棋盘
            send_update(cli_sockfd, move, player_turn);  // 通知两个客户端棋盘更新
            draw_board(board);  // 在服务器端绘制更新后的棋盘

            game_over = check_board(board, move);  // 检查游戏是否结束
            
            if (game_over == 1) {  // 如果有获胜者
                write_client_msg(cli_sockfd[player_turn], "WIN");  // 通知获胜玩家
                write_client_msg(cli_sockfd[(player_turn + 1) % 2], "LSE");  // 通知失败玩家
                printf("Player %d won.\n", player_turn);  // 记录获胜玩家
            }
            else if (turn_count == 8) {  // 如果棋盘已满且没有获胜者
                printf("Draw.\n");  // 记录平局
                write_clients_msg(cli_sockfd, "DRW");  // 通知两个玩家平局
                game_over = 1;  // 结束游戏
            }

            prev_player_turn = player_turn;  // 更新上一个玩家
            player_turn = (player_turn + 1) % 2;  // 切换到另一个玩家
            turn_count++;  // 增加回合计数
        }
    }

    printf("Game over.\n");  // 记录游戏结束

    // 关闭客户端连接
    close(cli_sockfd[0]);
    close(cli_sockfd[1]);

    // 使用互斥锁保护player_count的并发访问
    pthread_mutex_lock(&mutexcount);
    player_count--;  // 减少玩家计数（第一个玩家）
    printf("Number of players is now %d.", player_count);
    player_count--;  // 减少玩家计数（第二个玩家）
    printf("Number of players is now %d.", player_count);
    pthread_mutex_unlock(&mutexcount);
    
    free(cli_sockfd);  // 释放套接字数组内存
    pthread_exit(NULL);  // 退出线程
}

/**
 * @brief 主函数，服务器程序入口
 * @param argc 命令行参数数量
 * @param argv 命令行参数数组
 * @return 程序退出状态
 * @details 解析命令行参数，设置监听套接字，初始化互斥锁，然后进入主循环等待客户端连接
 */
int main(int argc, char *argv[])
{
    // 检查命令行参数是否正确
    if (argc < 2) {
        fprintf(stderr,"ERROR, no port provided\n");
        exit(1);
    }
    
    // 设置监听套接字
    int lis_sockfd = setup_listener(atoi(argv[1]));
    // 初始化互斥锁
    pthread_mutex_init(&mutexcount, NULL);

    while (1) {  // 主循环，不断处理新的游戏请求
        // 如果玩家数量小于等于252（还有空间容纳新的游戏）
        if (player_count <= 252) {
            // 为新游戏分配客户端套接字数组
            int *cli_sockfd = (int*)malloc(2*sizeof(int));
            memset(cli_sockfd, 0, 2*sizeof(int));
            
            // 等待两个客户端连接
            get_clients(lis_sockfd, cli_sockfd);
            
            // 创建新线程运行游戏
            pthread_t thread;
            int result = pthread_create(&thread, NULL, run_game, (void *)cli_sockfd);
            if (result){
                printf("Thread creation failed with return code %d\n", result);
                exit(-1);
            }
        }
    }

    // 以下代码实际上不会执行到，因为主循环是无限循环
    close(lis_sockfd);  // 关闭监听套接字
    pthread_mutex_destroy(&mutexcount);  // 销毁互斥锁
    pthread_exit(NULL);  // 退出主线程
}
