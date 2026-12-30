#                                                   shell

## 实现目标

| 编号 | 功能           | 具体要求                       |
| ---- | -------------- | ------------------------------ |
| 1    | 执行外部命令   | ls,pwd,cat等                   |
| 2    | 命令参数解析   | 支持多个参数，空格和引号       |
| 3    | 输入输出重定向 | <,>,>>                         |
| 4    | 管道           | 支持cmd1 \ \|cmd2\ \|cmd3      |
| 5    | 内置命令       | cd,cd-                         |
| 6    | 后台运行       | &                              |
| 7    | 信号和作业控制 | Clrl+C,前台和后台进程          |
| 8    | 界面和健壮性   | 美化提示符，内存管理，错误处理 |

## 第四章

#### 4.1文件描述符

##### 一.文件描述符

##### 1.(File Descriptor,简称 FD)在Linux中，进程打开一个文件后，内核会为这个进程分配一个整数，用来标识这个打开的文件，这个整数就是文件描述符

##### 2.例子

```c
int fd=open("test.txt",O_RDONLY);
```

##### 假设open( )成功返回：`fd=3`；那么3就是这个文件的文件描述符

##### 后面我们可以使用这个整数来读取文件：

```c
read(fd,buffer,sizeof(buffer));
```

##### 也可以关闭他

```c
close(fd);
```

##### 注：文件描述符只是一个整数，不是文件本身

##### 二.Linux默认的三个文件描述符

##### 每个新创建的进程通常会拥有三个已经打开的标准文件描述符

| 文件描述符 | 名称       | 默认用途           |
| ---------- | ---------- | ------------------ |
| 0          | stdin      | 键盘输入           |
| 1          | stdout     | 正常输出           |
| 2          | stderr     | 错误输出           |
| 3及以上    | 普通文件等 | 打开文件后通常分配 |

## 第五章

#### 5.1深入文件I/O

##### 一.dup( )

##### 1.dup( )可以复制一个已经打开的文件描述符

##### 2.头文件

```c
#include<unistd.h>
```

##### 3.函数原型

```c
int dup(int oldfd);
```

##### 参数：

##### -oldfd：需要复制的文件描述符

##### 返回值：

##### 成功：返回新的文件描述符

##### 失败：返回-1,并设置errno

##### 4.例子

```c
int fd=open("test.txt",O_WRONLY|O_CREAT,0644);
int new=dup(fd);
```

##### 二.dup2( )

##### 1.头文件

```c
include<unistd.h>
```

##### 2.函数原型

```c
int dup2(int oldfd,int newfd);
```

##### 参数：

##### oldfd:原来的文件描述符

##### newfd：你希望使用的目标文件描述符

##### 3.例子

```c
dup2(3,1);
```

##### 含义：让文件描述符1指向文件描述符3所指向的打开文件

##### 三.strchr( )

##### 为后面的重定向解析做准备

##### 1.头文件

```c
#include<string.h>
```

##### 2.函数原型

```c
char *strchr(const char *str,int c);
```

##### 作用：在字符串中查找指定字符第一次出现的位置

##### 3.例子

```c
char command[]="ls > output.txt";
char *p=strchr(command,'>');
```

##### p是指向字符串中的>

##### 如果没有找到，返回NULL

##### 三.`O_APPEND`

##### 1.作用：每次写入时追加到文件末尾

##### 例子

```C
//覆盖写入
open(filename,O_WRONLY|O_CREAT|O_TRUNC,0644);
//追加写入
open(filename,O_WRONLY|O_CREAT|O_APPEND,0644);
```



## 第六章

#### 6.1 进程与程序

##### 程序：包含一系列信息的文件

##### 进程：程序运行时的实例

#### 6.2 进程号和父进程号

##### 一.每个进程号都有自己的进程ID，称为PID

#####      可以用ps -ef来查看系统中的进程

#####      可以使用echo $$来查看Bash Shell的PID

##### 二.在c语言中可以使用

```c
#include <unistd.h>
pid_t getpid(void);
```

#####       获取当前进程的PID

#####       其中：

#####       1.unistd.h：声明getpid()

#####       2.pid_t：表示进程ID的类型

#####       3.getpid()：返回当前进程的PID

##### 三.父进程ID可以通过

```c
pid_t getppid(void);
```

#####       获取

##### 四.Linux进程通常具有父子关系

#####      例如我们在Bash中输入ls，Bash通常会去创建一个子进程，由子进程执行ls

#####      所以Bash是父进程，ls是子进程

##### 五.进程的生命周期

#####      进程不是永远存在的

#####      一般的经历过程为：

#####       1.创建

#####       2.就绪

#####       3.运行

#####       4.阻塞或等待

#####       5.终止

#####     需要认识的状态

| 状态         | 含义                                 |
| ------------ | ------------------------------------ |
| 运行         | 正在运行或等待CPU调度                |
| 可中断睡眠   | 等待某个事件                         |
| 不可中断睡眠 | 通常等待某些操作内核完成             |
| 僵尸         | 已经终止，但父进程尚未回收其退出状态 |

##### 六.输出当前进程PID和父进程PID的代码

```c
#include<stdio.h>
#include<unistd.h>
int main()
{
    pid_t get1=getpid();
    pid_t get2=getppid();
    printf("%d %d\n",get1,get2);
    return 0;
}
```

## 第二十四章

### 24.1

##### 一.fork()的作用

#####     当我们输入ls时，shell通常会创建一个子进程，再让子进程执行ls，而创建子进程就需要使用到fork()

#####     fork()是创建新进程的重要系统调用

##### 二.fork()的头文件和函数原型

#####     头文件：

```c
#include<unistd.h>
#include<sys/types.h>
```

#####     函数原型：

```c
pid_t fork(void)
```

#####     解释：

| 内容   | 含义                   |
| ------ | ---------------------- |
| pid_t  | PID的数据类型          |
| fork   | 创建子进程的函数       |
| void   | 不需要传入参数         |
| 返回值 | 用于区分父进程和子进程 |

##### 三.fork()的返回值

| 返回值 | 说明                   |
| ------ | ---------------------- |
| 大于0  | 父进程得到子进程的PID  |
| 等于0  | 当前执行代码的是子进程 |
| 等于-1 | 创建失败               |

##### 四.fork()的常见代码结构不关心子进程的退出

```c
pid_t pid=fork()
if(pid==-1)
{
   //创建失败
}
else if(pid==0)
{
   //子进程执行
}
else
{
   //父进程执行
}
```

##### 五.fork()失败的常见原因

##### 显示错误信息的errno和perror已经在ls时学习过，这里不做过多赘述

| 错误   | 含义                               |
| ------ | ---------------------------------- |
| EAGAIN | 进程数量或相关资源限制导致无法创建 |
| ENOMEM | 内核无法分配创建进程所需的内存     |
| ENOSYS | 系统不支持该操作                   |

##### 六.shell项目中的使用

```c
pid_t pid=fork();
if(pid==-1)
{
    perror("fork");
    return EXIT_FAILURE;
}
else if(pid==0)
{
    //子进程：准备执行外部命令
}
else
{
    //父进程：后续负责等待子进程
}
```

## 第二十五章

### 25.1 _exit()和exit()

##### 一.程序正常终止

##### 我们需要主动调用函数，让进程退出，这个时候我们就可以用到这两个函数

```c
exit(0);
_exit(0);
```

##### 二.exit()函数

##### 1.头文件

```c
#include<stdlib.h>
```

##### 2.函数原型

```c
void exit(int status);
```

##### 参数：status：进程退出状态

##### 常见用法：

##### 其中exit(0)代表正常退出

##### exit(1)代表发生错误，异常退出

##### 3.exit()的作用

##### 他不只是简单结束进程，还会进行清理工作，例如刷新标准I/O缓冲区和关闭标准I/O缓冲区

##### 三._exit()函数

##### 1.头文件

```c
#include<unistd.h>
```

##### 2.函数原型

```c
void _exit(int status);
```

##### 例子

```c
#include <unistd.h>

int main()
{
    _exit(0);
}
```

##### _exit()不会执行标准的I/O刷新缓冲区

##### 四.exit()和_exit()的区别

| 对比                       | exit()   | _exit()  |
| -------------------------- | -------- | -------- |
| 头文件                     | stdlib.h | unistd.h |
| 是否终止进程               | 是       | 是       |
| 是否刷新标准I/O缓冲区      | 是       | 否       |
| 是否调用atexit()注册的函数 | 是       | 否       |
| 是否进行标准I/O清理        | 是       | 否       |

### 25.2进程终止的细节

##### 一.看这段代码

```c
#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
int main()
{
    printf("hello");
    pid_t pid=fork();
    if(pid<0)
    {
        perror("fork");
        exit(EXIT_FAILURE);
    }else if(pid==0)
    {
        printf("child\n");
        exit(0);
    }else 
    {
        printf("parent\n");
        exit(0);
    }
    return 0;
}
```

##### 输出的结果为

```c
helloparent
hellochild
```

##### 我们可以看到这段代码的结果是输出了两次hello，这是为什么呢

##### 1.首先我们执行printf，因为没有换行符，所以hello留在了标准输出缓冲区里

##### 不关心子进程的退出2.然后我们执行fork()，创建了子进程，此时我们的父进程和子进程的缓冲区都有hello

##### 3.我们再分别执行exit(0)，两个进程退出时，都会刷新自己的标准输出刷新区

##### 所以hello被输出了两次

##### 二.解决问题的办法

##### 用之前学习的_exit()就不会刷新缓冲区，就只会输出一次hello

##### 三.常见标准文件描述符

| 名称          | 数值 | 含义     |
| ------------- | ---- | -------- |
| STDIN_FILENO  | 0-   | 标准输入 |
| STDOUT_FILENO | 1    | 标准输出 |
| STDERR_FILENO | 2    | 标准错误 |

## 第二十六章

#### 26.1.1wait()

##### 一.wait()

##### 头文件

```c
#include<sys/types.h>
#include<sys/wait.h>
```

##### 函数原型

```c
pid_t wait(int *status);
```

##### 参数：

##### 1.status：用于接收子进程的终止状态

##### 2.如果不关心子进程的退出状态，可以传入NULL

##### 返回值：

##### 1.成功：返回已经终止的子进程PID；

##### 2.失败：返回-1,可以通过errno判断错误原因

##### 代码示例

```c
int status;
pit_t result=wait(&status);
if(result==-1)
{
perror("wait");
}
else
{
printf("被回收的子进程 PID：%d\n",result);
}
```

##### 作用：让父进程等待子进程结束，并回收已经终止的子进程，避免僵尸进程

##### 二.四个重要宏

##### 头文件

```c
#include<sys/wait.h>
```

##### 1.`WIFEXITED(status)`

##### 判断子进程是否正常终止

##### 例如子进程执行`exit(0)`,`exit(1)`，都属于正常终止，如果为正常终止，则`WIFEXITED(status)` 返回真

##### 2.`WEXITSTATUS(status)`

##### 获取子进程正常终止时的退出状态码

##### 例如子进程执行`exit(0)`，那么`WEXITSTATUS(status)`得到0

##### 注意：只有 `WIFEXITED(status)` 为真时，才应该调用 `WEXITSTATUS(status)`

##### 3.`WIFSIGNALED(status)`

##### 判断子进程是否因为信号而终止

##### 例如子进程被`SIGTERM`终止，如果是因为信号终止，该宏返回真

##### 4.`WTERMSIG(status)`

##### 获取导致子进程终止的信号编号，只有`WIFSIGNALED(status)` 为真时才应该使用它

##### 例子：

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(void)
{
    pid_t pid = fork();

    if (pid == -1)
    {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    else if (pid == 0)
    {
        printf("我是子进程\n");

        exit(5);
    }
    else
    {
        int status;

        pid_t result = wait(&status);

        if (result == -1)
        {
            perror("wait");
            exit(EXIT_FAILURE);
        }

        printf("回收的子进程 PID：%d\n", result);

        if (WIFEXITED(status))
        {
            printf("子进程正常终止\n");
            printf("退出码：%d\n", WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            printf("子进程被信号终止\n");
            printf("信号编号：%d\n", WTERMSIG(status));
        }
    }

    return 0;
}
```

##### 总结：

| 函数或宏            | 作用                           |
| ------------------- | ------------------------------ |
| wait(&status)       | 等待并回收子进程，同时获取状态 |
| WIFEXITED(status)   | 判断是否正常终止               |
| WEXITSTATUS(status) | 获取正常退出时的退出码         |
| WIFSIGNALED(status) | 判断是否被信号终止             |
| WTERMSIG(status)    | 获取导致终止的信号编号         |

##### 三.回收子进程

##### 1.僵尸进程：子进程执行完毕后，虽然停止了运行，但是内核还需要保留他的一些退出信息，这些信息需要留给父进程读取，如果父进程一直不调用wait()或相关等待函数，已经终止的子进程就可能变为僵尸进程

#### 26.1.3等待状态值

##### 一.`waitpid()`

##### `waitpid()` 可以让父进程**指定等待某一个子进程**，并且还能控制等待方式

##### 1.函数声明

```c
#include <sys/types.h>
#include <sys/wait.h>

pid_t waitpid(pid_t pid, int *status, int options);
```

##### pid：决定等待哪一个子进程

| pid 的值  | 含义                                   |
| --------- | -------------------------------------- |
| pid > 0   | 等待 PID 等于 pid 的子进程             |
| pid == -1 | 等待任意一个子进程，类似 `wait()`      |
| pid == 0  | 等待与调用进程属于同一个进程组的子进程 |
| pid < -1  | 等待进程组 ID 等于 `-pid` 的子进程     |

##### status:用来接收子进程的退出状态

##### 例子：

```c
int status;
waitpid(pid, &status, 0);
```

##### options:用于控制等待方式

##### 0：阻塞等待，子进程没结束就一直等待

##### `WNOHANG`：非阻塞等待，子进程没结束就立即返回，不会一直等待

##### 二.`waitpid()`的返回值

| 返回值 | 含义                                     |
| ------ | ---------------------------------------- |
| \> 0   | 成功回收了一个子进程，返回它的 PID       |
| == 0   | 使用了 `WNOHANG`，但指定的子进程尚未结束 |
| == -1  | 调用失败，错误原因记录在 `errno` 中      |

## 第二十七章

#### 27.2`exec()`

##### 一.`exec`的作用

##### 当我们使用fork创建子进程后，还需要让子进程来执行我们想要的程序，这个时候就需要用到`exec`

##### 二.`exec`是什么

##### 用一个新程序替换当前进程正在执行的程序

##### 三.execvp()

##### 1.头文件

```c
#include <unistd.h>
```

##### 2.函数

```c
int execvp(const char *file, char *const argv[]);
```

##### file:要执行的程序名称，例如"ls"

##### argv：传递给程序的命令行参数数组，最后一个元素必须是NULL

##### 例子：

```c
char *args[] = {"ls", "-l", NULL};

execvp("ls", args);
```

##### 这个例子就相当于在终端输入ls-l

##### 3.返回值

##### 1.执行成功：不会返回到原来的代码

##### 2.执行失败：返回-1,并设置errno

# shell任务实现时学习的知识

#### 一.fgets()

##### 1.头文件

```c
#include <stdio.h>
```

##### 2.函数原型

```c
char *fgets(char *s, int size, FILE *stream);
```

##### `s`：存储输入内容的字符数组

##### `size`：最多读取多少个字符（包括结尾的 `'\0'`）

##### `stream`：从哪里读取，`stdin` 表示标准输入

##### 3.例子

```c
char command[1024];

fgets(command, sizeof(command), stdin);
```

##### fflush(stdout):立即刷新标准输出缓冲区，保证提示符显示出来，不必等到下一次换行

##### 二.strtok()

##### 1.头文件：

```c
#include <string.h>
```

##### 2.函数

```c
char *strtok(char *str, const char *delim);
```

##### 作用：按照指定分隔符拆分字符串

##### 3.例子

```c
char command[]="ls -l /home";
char *token=strtok(command," ");
while(token!=null)
{
printf("%s\n",token);
token=strtok(NULL," ");
}
```

##### 三.strcspn()

##### 1.函数

```c
size_t strcspn(const char *s,const char *reject);
```

##### 作用：从字符串开头开始，计算连续多少个字符不属于reject中的字符集合

##### 2.例子

```c
char text[]="input.txt > output.txt";
size_t n=strcspn(text," >\n");
```

##### 这里在遇到空格，`>`和换行符时停止

##### 四.chdir()函数

##### 1.作用

##### chdir()是linux提供的系统调用接口，用来改变调用他的进程的当前工作目录

##### 2.函数原型

```c
#include<unistd.h>
int chdir(cont char *path);
```

##### path:目标目录，可以是绝对路径，也可以是相对路径

##### 3.返回值

| 返回值 | 含义              |
| ------ | ----------------- |
| 0      | 成功              |
| -1     | 失败，并设置errno |

##### 4.例子

```c
if(chdir("/tmp")==-1)
{
perror("chdir");
}
```

##### 如果`/tmp`存在并且有权限访问，调用他的进程就会切换到`/tmp`

##### 五.getenv()

##### 1.作用

##### 用户主目录通常保存在环境变量HOME中

##### 2.例子

##### c语言可以通过getenv获取环境变量

##### 3.头文件

```c
#include<stdlib.h>
```

##### 4.函数原型

```c
char *getenv(const char *name);
```

##### 5.例子

```c
char *home=getenv("HOME");
```

##### 此时home指向环境变量HOME对应的字符串

##### 注意：

##### （1）如果环境变量不存在，getenv()返回NULL

##### （2）返回的指针由系统环境管理，不要对他调用free()

##### 六.getcwd()

##### 1.作用

##### 获取当前工作目录，并且把目录路径保存到一个字符数组中

##### 2.头文件

```c
#include<unistd.h>
```

##### 3.函数原型

```c
char *getcwd(char *buf,size_t size);
```

| 参数 | 含义                           |
| ---- | ------------------------------ |
| buf  | 用来存放当前工作目录的字符数组 |
| size | 字符数组的容量                 |

##### 4.返回值

##### （1）成功：返回`buf`

##### （2）失败：返回`NULL`，并设置`errno`

# 管道的实现

#### 一.管道

##### 1.例子

```c
ls | grep.c
```

##### ls：列出当前目录中的文件

##### grep.c：从输入内容中筛选包含.c的行

##### 正常情况下，`ls` 会把结果输出到终端，但有了管道之后，`ls` **的输出不再直接去终端，而是进入管道；`grep` 从管道中读取这些内容

#### 二.pipe()函数

##### 1.头文件

```c
#include <unistd.h>
```

##### 2.函数原型

```c
int pipe(int pipefd[2]);
```

##### pipefd:一个包含两个整数的数组

##### 3.例子

```c
int pipefd[2];

if(pipe(pipefd)==-1)
{
    perror("pipe");
    return 1;
}
```

##### 4.pipe的作用

##### （1）pipefd[0]:从管道中读取数据

##### （2）pipefd[1]:向管道中写入数据

#### 三.strtok_r

##### 1.函数原型

```c
char *strtok_r(char *tr,const char *delim,char **saveptr);
```

##### 2.作用

##### 使用自己提供的saveptr保存拆分位置

#### 四.issspace()

##### 1.头文件

```c
#include<ctyps.h>
```

##### 2.作用

##### 可以判断字符是否是空白字符

##### 3.例子

```c
if(isspace(command[i]))
{

}
```

# 终止信号的实现

#### 一.kill()

##### 1.头文件

```c
#include<sys/types.h>
#include<signal.h>
```

##### 2.函数原型

```c
int kill(pid_t pid,int sig);
```

##### pid:目标进程的PID

##### sig:要发送的信号例如`SIGTERM`

##### 3.返回值

##### （1）成功：返回0

##### （2）失败：返回-1,并设置errno

##### 4.例子

```c
kill(pids[j],SIGTERM);
```

##### 含义：向PID为pids[j]的进程发送`SIGTERM`信号，请求他终止

#### 二.信号

| 信号    | 含义               | 常见触发方式         |
| ------- | ------------------ | -------------------- |
| SIGINT  | 中断信号           | 终端按下Crtl+C       |
| SIGTERM | 终止信号           | 使用kill请求进程退出 |
| SIGKILL | 强制终止信号       | 使用kill-9           |
| SIGSTOP | 暂停进程           | 使用kill -Stop       |
| SIGCONT | 恢复进程           | 使用kill -CONT       |
| SIGCHLD | 子进程状态发生变化 | 子进程退出或停止     |

#### 三.捕捉，忽略阻塞信号

##### 1.捕捉

##### 程序提前注册一个信号处理函数，当信号到达时，执行这个函数

##### 例子：

```c
#include <stdio.h>
#include <unistd.h>
#include <signal.h>

void handler(int sig)
{
    printf("收到信号：%d\n", sig);
}

int main()
{
    signal(SIGINT, handler);

    while(1)
    {
        printf("程序正在运行\n");
        sleep(1);
    }

    return 0;
}
```

##### 2.忽略

##### 程序告诉内核，时到某个信号时，不执行默认动作，也不执行用户处理函数

##### 例子

```c
signal(SIGINT, SIG_IGN);
```

##### SIGINT：要处理的信号

##### SIG_IGN:忽略信号

##### 3.阻塞

##### 暂时不让指定信号被递送给进程，信号先保持为待处理状态

##### 例子

```c
sigset_t set;

sigemptyset(&set);
sigaddset(&set, SIGINT);

sigprocmask(SIG_BLOCK, &set, NULL);
```

##### 意思：

##### 定义一个信号集合

##### 清空信号集合

##### 将SIGINT加入集合

##### 阻塞SIGINT

#### 四.signal()

##### 1.头文件

```c
#include<signal.h>
```

##### 2.函数原型

```c
void(*signal(int signum, void (*handler)(int)))(int);
```

##### signum：要设置的信号

##### handler：受到信号后采用的处理方式

##### 3.handler常见的三种取值

##### （1）使用自定义函数捕获信号

```c
void handler(int sig)
{
    // 处理信号
}
signal(SIGINT, handler);
```

##### 收到SIGINT后，系统会调用handler( )

##### （2）忽略信号

```C
signal(SIGINT,SIG_IGN);
```

##### 受到信号后忽略他

##### （3）恢复默认处理方式

```C
signal(SIGNINT,SIG_DFL);
```

##### 让信号采用系统规定的默认动作

##### 例如，SIGINT的默认动作通常是终止进程

#### 五.sigaction

##### 1.头文件

```c
#include<signal.h>
```

##### 2.函数原型

```c
int sigaction(int signum,const struct sigaction *act,struct sigaction *oldact);
```

##### signum:要设置的信号

##### act:新的信号处理设置

##### oldact:保存原来的信号处理设置，可以为NULL

##### 3.返回值

##### 成功：返回0

##### 失败：返回-1,并设置errno

#### 六.struct sigaction

##### 1.主要成员

```c
struct sigaction
{
void(*sa_handler)(int);
sigset_t sa_mask;
int sa_falgs;
};
```

| 成员       | 作用                               |
| ---------- | ---------------------------------- |
| sa_handler | 指定信号处理函数                   |
| sa_mask    | 处理信号期间需要额外阻塞的信号集合 |
| sa_flags   | 设置额外行为                       |

##### 2.例子

```c
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>

void handler(int sig)
{
    const char msg[] = "收到 SIGINT！\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

int main()
{
    struct sigaction act;

    memset(&act, 0, sizeof(act));

    act.sa_handler = handler;

    sigemptyset(&act.sa_mask);

    act.sa_flags = 0;

    if(sigaction(SIGINT, &act, NULL) == -1)
    {
        perror("sigaction");
        return 1;
    }

    while(1)
    {
        printf("程序正在运行...\n");
        sleep(1);
    }

    return 0;
}
```

- ##### `sa_mask` 是一个信号集合。

- ##### `sigemptyset()` 将这个集合初始化为空集合。

- ##### 空集合表示：没有额外指定需要阻塞的信号。

##### `sigfillset()` 包含所有可加入信号集合的信号，但不能因此认为所有信号都能被阻塞。例如 `SIGKILL` 和 `SIGSTOP` 不能被阻塞。

#### 七.主要函数

##### 1.函数

| 函数            | 作用                 |
| --------------- | -------------------- |
| `sigemptyset()` | 清空集合             |
| `sigfillset()`  | 填入所有可添加的信号 |
| `sigaddset()`   | 添加指定信号         |
| `sigdelset()`   | 删除指定信号         |
| `sigismember()` | 检查信号是否存在     |

##### 2.例子

```c
sigset_t set;

sigemptyset(&set);
```

```c
sigaddset(&set, SIGINT);
sigaddset(&set, SIGTERM);
```

```c
sigdelset(&set, SIGINT);
```

```c
if (sigismember(&set, SIGTERM) == 1)
{
    printf("包含 SIGTERM\n");
}
```

返回值：

- `1`：包含这个信号。
- `0`：不包含这个信号。
- `-1`：发生错误。

#### 八.sigprocmask

##### 1.函数原型

```c
sigprocmask(SIG_BLOCK, &set, NULL);
```

| 参数        | 含义                       |
| ----------- | -------------------------- |
| `SIG_BLOCK` | 阻塞集合中的信号           |
| `&set`      | 要阻塞的信号集合           |
| `NULL`      | 不需要获取原来的信号屏蔽字 |

| 参数          | 作用                         |
| ------------- | ---------------------------- |
| `SIG_BLOCK`   | 添加需要阻塞的信号           |
| `SIG_UNBLOCK` | 从阻塞集合中解除指定信号     |
| `SIG_SETMASK` | 用指定集合替换当前信号屏蔽字 |

#### 九.sigpending()

##### 1.作用：获取当前进程的待处理信号集合

##### 2,函数原型

```c
int sigpending(sigset_t*set);
```

##### set:用于接收当前进程的待处理信号集合

##### 3.返回值：

##### 成功：0

##### 失败：-1

##### 4.例子：

```c
sigset_t pending;

if (sigpending(&pending) == -1)
{
    perror("sigpending");
    return 1;
}

if (sigismember(&pending, SIGINT) == 1)
{
    printf("SIGINT 正在等待处理\n");
}
```

#### 十.sigaction()

##### 1.函数原型

```c
int sigaction(int signum,const struct sigaction *act,struct sigaction *oldact);
```

##### signum:要设置处理方式的信号，例如SIGINT

##### act:新的信号处理方式

##### oldact:保存原来的信号处理方式，可以传NULL

##### 2.返回值：

##### 成功：0

##### 失败：-1,并设置errno

#### 十一.struct sigaction

```c
struct sigaction {
    void (*sa_handler)(int);
    sigset_t sa_mask;
    int sa_flags;
};
```

##### void(*sa_handler)(int):函数指针，用于指定受到信号时调用哪个函数

##### 1.例子：

```c
void handler(int sig)
{
    // 处理信号
}
```

##### 把他设置给sa_handler,就相当于告诉操作系统：收到指定信号的时候，请调用handler函数

##### 2.特殊值：

| 值        | 含义                   |
| --------- | ---------------------- |
| `SIG_DFL` | 使用信号的默认处理动作 |
| `SIG_IGN` | 忽略这个信号           |

##### 3.sa_mask:信号处理期间的信号屏蔽集合，例如可以设置再执行handler期间暂时阻塞其他信号

##### 4.sa_flags:控制信号处理行为的标志

#### 十二.setpgid()

##### 进程组：一个进程组可以包含多个进程，每一个进程组都有一个PGID（进程组ID）

##### 1.头文件

```c
#include<unistd.h>
```

##### 2.函数原型

```c
int setpgid(pid_t pid,pid_t pgid);
```

##### pid:指定要修改哪个进程的进程组

##### pgid:指定要加入哪个进程组

##### 3.返回值

##### 成功：0

##### 失败：-1,并设置errno

#### 十三.tcsetpgrp()

##### 1.头文件

```c
#include<unistd.h>
```

##### 2.函数原型

```c
int tcsetpgrp(int fd,pid_t pgrp);
```

##### fd:指向控制终端的文件描述符

##### pgrp：要设置为前台的进程组PGID

##### 3.作用

##### 设置指定终端的前台进程组

##### 4.例子

```c
tcsetpgrp(STDIN_FILENO, 2001);
```

##### 意思为将标准输入对应的终端的的前台进程组设置为PGID=2001的进程组

# Ctrl+Z

#### 一.发送的信号和效果

##### 1.SIGTSTP，暂停前台作业

##### 2.例子

```c
my_shell$ sleep 100
```

##### 此时sleep正在前台运行

##### 按Ctrl+Z为sleep暂停，但是i进程没有退出，之后可以恢复运行

#### 二.WUNTRACED

##### 我们需要让waitpid()也能报告子进程暂停的状态，就需要

```c
waitpid(pid, &status, WUNTRACED);
```

##### WUNTRACED：允许waitpid()报告已经停止的子进程状态

##### WIFTOPPED(status):检查子进程是否因为信号而停止

##### WSTOPSIG(status):获取导致子进程停止的信号

| 宏                     | 判断的状态               |
| ---------------------- | ------------------------ |
| `WIFEXITED(status)`    | 子进程正常退出           |
| `WIFSIGNALED(status)`  | 子进程被信号终止         |
| `WIFSTOPPED(status)`   | 子进程被信号暂停         |
| `WIFCONTINUED(status)` | 子进程从暂停状态恢复运行 |

| 判断                   | 含义             | 更新状态 |
| ---------------------- | ---------------- | -------- |
| `WIFSTOPPED(status)`   | 子进程暂停       | `1`      |
| `WIFEXITED(status)`    | 子进程正常退出   | `2`      |
| `WIFSIGNALED(status)`  | 子进程被信号终止 | `2`      |
| `WIFCONTINUED(status)` | 子进程恢复运行   | `0`      |

##### 注：负数 PID 在 `kill()` 中表示向指定进程组发送信号。

# Job

#### 一.

##### 1.需要保存的信息

1. ##### `pgid`：整个作业的进程组 ID。

2. ##### `pids`：作业中每个子进程的 PID。

3. ##### `command`：原始命令字符串。

##### 2.结构体初步设计

```c
typedef struct
{
    pid_t pgid;          // 作业的进程组 ID
    pid_t pids[100];     // 子进程 PID 数组
    int process_count;   // 子进程数量
    int states[100];     // 子进程状态
    char command[1024];  // 原始命令
} Job;
```

# fg %1

#### 一.tcsetpgrp()

##### 1.头文件

```c
#include<unistd.h>
```

##### 2.函数原型

```c
int tcsetpgrp(int fd,pid_t pgrp);
```

##### fd:终端文件描述符

##### pgrp：要获得终端控制权的进程组ID

##### 3.返回值

##### 成功：返回0

##### 失败：返回-1

# bg %

#### 一.**sigaction()**

##### 1.函数原型

```c
int sigaction(int signum,
              const struct sigaction *act,
              struct sigaction *oldact);
```

| 参数     | 含义                         |
| -------- | ---------------------------- |
| `signum` | 要处理的信号，例如 `SIGCHLD` |
| `act`    | 新的信号处理设置             |
| `oldact` | 保存旧设置，可以传 `NULL`    |

##### 2.返回值

- ##### 成功：`0`

- ##### 失败：`-1`
