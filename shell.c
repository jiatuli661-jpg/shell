#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<sys/types.h>
#include<string.h>
#include<fcntl.h>
#include<ctype.h>
#include<signal.h>
#include<errno.h>
typedef struct 
{
    pid_t pgid;          // 作业的进程组 ID
    pid_t pids[100];     // 子进程 PID 数组
    int process_count;   // 子进程数量
    int states[100];     // 子进程状态
    char command[1024];  // 原始命令
}Job;
Job jobs[100];
int job_count=0;
void update_job_status(pid_t pid)
{
    for(int i=0;i<job_count;i++)
    {
        for(int j=0;j<jobs[i].process_count;j++)
        {
            if(jobs[i].pids[j]==pid)
            {
                jobs[i].states[j]=2;
                return;
            }
        }
    }
}
void reap_children(void)
{
    int status;
    pid_t pid;
    // 1. 回收已经结束的子进程
    for(;;)
    {
        pid=waitpid(-1,&status,WNOHANG);
        if(pid>0)
        {
            //更新对应子进程的状态
            update_job_status(pid);
        }else if(pid==-1&&errno==EINTR)
        {
            //被信号中断，重新尝试
            continue;
        }else {
            if(pid==-1&&errno!=ECHILD)
            {
                perror("waitpid");
            }
            break;
        }
    }
    //检查哪些作业的所有进程都已经结束
    for(int i=0;i<job_count;)
    {
        int all_done=1;
        for(int j=0;j<jobs[i].process_count;j++)
        {
            if(jobs[i].states[j]!=2)
            {
                all_done=0;
                break;
            }
        }
        //所有进程都结束，打印通知并且删除作业
        if(all_done)
        {
            printf("[%d] Done    %s\n",i+1,jobs[i].command);
            //后面的作往前移
            for(int k=i;k<job_count-1;k++)
            {
                jobs[k]=jobs[k+1];
            }
            job_count--;
        }else {
            i++;
        }
    }
    fflush(stdout);
}
//标记是否有子进程状态发生变化
volatile sig_atomic_t child_changed=0;
//SIGCHLD信号处理函数
void sigchld_handler(int sig)
{
    (void)sig;
    child_changed=1;
}
int main()
{
    char command[1024];
    char old_path[1024]="";
    char temp_path[1024];
    pid_t shell_pgid=getpid();
    if(getpgrp()!=shell_pgid)
    {
        if(setpgid(0,shell_pgid)==-1)
        {
            perror("setpgid shell");
            return 1;
        }
    }
    if(!isatty(STDIN_FILENO))//用于判断标准输入是否连接到终端
    {
        fprintf(stderr,"shell需要在终端运行\n");
        return 1;
    }
    struct sigaction sa_ttou;
    sa_ttou.sa_handler=SIG_IGN;
    sigemptyset(&sa_ttou.sa_mask);
    sa_ttou.sa_flags=0;
    if(sigaction(SIGTTOU,&sa_ttou,NULL)==-1)
    {
        perror("sigaction SIGTTOU");
        return 1;
    }
    if(tcsetpgrp(STDIN_FILENO,shell_pgid)==-1)
    {
        perror("tcsetpgrp shell");
        return 1;
    }
    struct sigaction sa;
    sa.sa_handler=SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags=0;
    if(sigaction(SIGINT,&sa,NULL)==-1)
    {
        perror("sigaction");
        return 1;
    }
    struct sigaction sa_tstp;
    sa_tstp.sa_handler=SIG_IGN;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags=0;
    if(sigaction(SIGTSTP,&sa_tstp,NULL)==-1)
    {
        perror("sigaction");
        return 1;
    }
    struct sigaction sa_child;
    memset(&sa_child,0,sizeof(sa_child));
    sa_child.sa_handler=sigchld_handler;
    sigemptyset(&sa_child.sa_mask);
    sa_child.sa_flags=0;
    if(sigaction(SIGCHLD,&sa_child,NULL)==-1)
    {
        perror("sigaction");
        return 1;
    }
    while(1)
    {
        if(child_changed)
        {
            child_changed=0;
            reap_children();
        }
        printf("my_shell$ ");
        fflush(stdout);
        while(fgets(command,sizeof(command),stdin)==NULL)
        {
            if(errno==EINTR)
            {
                clearerr(stdin);
                if(child_changed)
                {
                    child_changed=0;
                    reap_children();
                }
                continue;
            }
            break;
        }
        command[strcspn(command,"\n")]='\0';
        if(child_changed)
        {
            child_changed=0;
            reap_children();
        }
        //保存用户输入的原始命令
        char original_command[1024];
        snprintf(original_command,sizeof(original_command),"%s",command);
        //判断是否为后台命令
        int background=0;
        int len=strlen(command);
        if(len>0 && command[len-1]=='&')
        {
            background=1;
            command[len-1]='\0';
        }
        char *pipe_pos=strchr(command,'|');
        if(pipe_pos!=NULL)
        {
            //1.检查管道语法
            int invalid_pipe=0;
            //管道语法检查代码，下一步填写
            for(int i=0;command[i]!='\0';i++)
            {
                if(command[i]=='|')
                {
                    //检查左侧
                    int j=i-1;
                    while(j>=0&&isspace((unsigned char)command[j]))
                    {
                        j--;
                    }
                    if(j<0||command[j]=='|')
                    {
                        invalid_pipe=1;
                        break;
                    }
                    //检查右侧
                    j=i+1;
                    while(command[j]!='\0'&&isspace((unsigned char)command[j]))
                    {
                        j++;
                    }
                    if(command[j]=='|'||command[j]=='\0')
                    {
                        invalid_pipe=1;
                        break;
                    }
                }
            }
            if(invalid_pipe)
            {
                printf("管道命令不完整\n");
                continue;
            }
            //2.保存每条管道命令的参数
            char *cmds[100][100];
            char *input_files[100]={NULL};//第i条命令的输入文件
            char *output_files[100]={NULL};//第i条命令的输出文件
            char append_modes[100]={0};//是否使用追加模式
            int N=0;
            int parse_error=0;
            //3.拆分多级管道命令
            char *save_pipe=NULL;
            char *part=strtok_r(command,"|",&save_pipe);
            while(part!=NULL&&N<100)
            {
                int argc=0;
                char *save_arg=NULL;
                char *token=strtok_r(part," \t\n",&save_arg);
                while(token!=NULL)
                {
                    if(argc>=99)
                    {
                        printf("单条命令参数过多\n");
                        parse_error=1;
                        break;
                    }
                    //处理输入重定向<
                    if(strcmp(token,"<")==0)
                    {
                        if(input_files[N]!=NULL)
                        {
                            printf("输入重定向不能重复\n");
                            parse_error=1;
                            break;
                        }
                        token=strtok_r(NULL," \t\n",&save_arg);
                        if(token==NULL||strcmp(token,"<")==0||strcmp(token,">")==0||strcmp(token,">>")==0)
                        {
                            printf("输入文件名无效\n");
                            parse_error=1;
                            break;
                        }
                        input_files[N]=token;
                    }
                    //处理输出重定向>和>>
                    else if(strcmp(token,">")==0||strcmp(token,">>")==0)
                    {
                        if(output_files[N]!=NULL)
                        {
                            printf("输出重定向不能重复\n");
                            parse_error=1;
                            break;
                        }
                        if(strcmp(token,">>")==0)
                        {
                            append_modes[N]=1;
                        }
                        token=strtok_r(NULL," \t\n",&save_arg);
                        if(token==NULL||strcmp(token,"<")==0||strcmp(token,">")==0||strcmp(token,">>")==0)
                        {
                            printf("输出文件名无效\n");
                            parse_error=1;
                            break;
                        }
                        output_files[N]=token;
                    }
                    //普通参数
                    else{
                        if(argc>=99)
                        {
                            printf("单条命令参数过多\n");
                            parse_error=1;
                            break;
                        }
                        cmds[N][argc]=token;
                        argc++;
                    }
                    token=strtok_r(NULL," \t\n",&save_arg);
                }
                if(parse_error)
                {
                    break;
                }
                cmds[N][argc]=NULL;
                if(argc==0)
                {
                    printf("管道命令不完整\n");
                    parse_error=1;
                    break;
                }
                N++;
                part=strtok_r(NULL,"|",&save_pipe);
            }
            if(parse_error==1)
            {
                continue;
            }
            if(part!=NULL)
            {
                printf("管道命令数量过多\n");
                continue;
            }
            if(N<2)
            {
                printf("管道命令不完整\n");
                continue;
            }
            int redirect_invalid=0;
            for(int i=0;i<N;i++)
            {
                if(input_files[i]!=NULL&&i!=0)
                {
                    printf("只有第一条管道命令允许输入重定向\n");
                    redirect_invalid=1;
                    break;
                }
                if(output_files[i]!=NULL&&i!=N-1)
                {
                    printf("只有最后一条管道命令允许输出重定向\n");
                    redirect_invalid=1;
                    break;
                }
            }
            if(redirect_invalid)
            {
                continue;
            }
            //4.创建N-1条管道
            int pipefd[99][2];
            int pipe_failed=0;
            for(int i=0;i<N-1;i++)
            {
                if(pipe(pipefd[i])==-1)
                {
                    perror("pipe");
                    pipe_failed=1;
                    //关闭之前已经成功创建的管道
                    for(int j=0;j<i;j++)
                    {
                        close(pipefd[j][0]);
                        close(pipefd[j][1]);
                    }
                    break;
                }
            }
            if(pipe_failed)
            {
                continue;
            }
            //5.保存每个进程的pid
            pid_t pids[100];
            //6.创建N个子进程
            int created=0;
            int fork_failed=0;
            int states[100];
            for(int i=0;i<N;i++)
            {
                states[i]=0;
            }
            for(int i=0;i<N;i++)
            {
                pids[i]=fork();
                if(pids[i]==-1)
                {
                    perror("fork");
                    fork_failed=1;
                    break;
                }
                if(pids[i]==0)
                {
                    struct sigaction sa_child;
                    pid_t pgid;
                    if(i==0)
                    {
                        pgid=0;
                    }else {
                        pgid=pids[0];
                    }
                    if(setpgid(0,pgid)==-1)
                    {
                        perror("setpgid");
                        _exit(1);
                    }
                    sa_child.sa_handler=SIG_DFL;
                    sigemptyset(&sa_child.sa_mask);
                    sa_child.sa_flags=0;
                    if(sigaction(SIGINT,&sa_child,NULL)==-1)
                    {
                        perror("sigaction child");
                        _exit(1);
                    }
                    if(sigaction(SIGTSTP,&sa_child,NULL)==-1)
                    {
                        perror("sigaction");
                    }
                    //连接标准输入
                    if(i>0)
                    {
                        if(dup2(pipefd[i-1][0],STDIN_FILENO)==-1)
                        {
                            perror("dup2 stdin");
                            _exit(1);
                        }
                    }
                    //连接标准输出
                    if(i<N-1)
                    {
                        if(dup2(pipefd[i][1],STDOUT_FILENO)==-1)
                        {
                            perror("dup2 stdout");
                            _exit(1);
                        }
                    }
                    if(input_files[i]!=NULL)
                    {
                        int fd=open(input_files[i],O_RDONLY);
                        if(fd==-1)
                        {
                            perror("open");
                            _exit(1);
                        }
                        if(dup2(fd,STDIN_FILENO)==-1)
                        {
                            perror("dup2");
                            close(fd);
                            _exit(1);
                        }
                        close(fd);
                    }
                        if(output_files[i]!=NULL)
                        {
                            int flags=O_WRONLY|O_CREAT;
                            
                            if(append_modes[i])
                            {
                                flags|=O_APPEND;
                            }else {
                                flags|=O_TRUNC;
                            }
                            int fd=open(output_files[i],flags,0644);
                            if(fd==-1)
                            {
                                perror("open");
                                _exit(1);
                            }
                            if(dup2(fd,STDOUT_FILENO)==-1)
                            {
                                perror("dup2");
                                close(fd);
                                _exit(1);
                            }
                            close(fd);
                        }            
                 for(int j=0;j<N-1;j++)
                    {
                        close(pipefd[j][0]);
                        close(pipefd[j][1]);
                    }
                    execvp(cmds[i][0],cmds[i]);
                    perror("execvp");
                    _exit(127);
                }
                pid_t pgid=pids[0];
                if(setpgid(pids[i],pgid)==-1)
                {
                    perror("setpgid");
                }
                created++;
            }
            for(int j=0;j<N-1;j++)
            {
                close(pipefd[j][0]);
                close(pipefd[j][1]);
            }
                if(fork_failed)
                    {
                        //终止已经创建的子进程
                        for(int j=0;j<created;j++)
                        {
                            if(kill(pids[j],SIGTERM)==-1&&errno!=ESRCH)//ESRCH:进程可能已经退出，不再存在
                            {
                                perror("kill");
                            }
                        }
                        //回收循环
                        for(int j=0;j<created;j++)
                        {
                            while(waitpid(pids[j],NULL,0)==-1)
                            {
                                if(errno==EINTR)//EINTR：等待被信号中断，需要重新等待
                                {
                                    continue;
                                }
                                if(errno!=ECHILD)//ECHILD：这个子进程已经没有可等待的状态
                                {
                                    perror("waitpid");
                                }
                                break;
                            }
                        }
                        continue;
                    }
                    if(created==0)
                    {
                        continue;
                    }
                    //后台多级管道处理
                    if(background)
                    {
                        if(job_count<100)
                        {
                            //保存整个管道的进程组ID
                            jobs[job_count].process_count=created;
                            //保存每个子进程的PID和状态
                            for(int j=0;j<created;j++)
                            {
                                jobs[job_count].pids[j]=pids[j];
                                jobs[job_count].states[j]=states[j];
                            }
                            //保存原始命令
                            snprintf(jobs[job_count].command,sizeof(jobs[job_count].command),"%s",original_command);
                            job_count++;
                            printf("[%d] %d\n",job_count,pids[0]);
                        }else {
                            printf("作业表满了\n");
                            if(kill(-pids[0],SIGTERM)==-1)
                            {
                                perror("kill");
                            }
                            //回收已经创建的子进程
                            for(int j=0;j<created;j++)
                            {
                                while(waitpid(pids[j],NULL,0)==-1)
                                {
                                    if(errno==EINTR)
                                    {
                                        continue;
                                    }
                                    if(errno!=ECHILD)
                                    {
                                        perror("waitpid");
                                    }
                                    break;
                                }
                            }
                        }
                        continue;
                    }
                    int forgiven=0;
                    if(!fork_failed)
                    {
                        if(tcsetpgrp(STDIN_FILENO,pids[0])==-1)
                        {
                            perror("tcsetpgrp");
                        }else {
                            forgiven=1;
                        }
                    }    
                    int finish=0;
                    int jobstop=0;
                    while(!finish)
                    {
                        int status;
                        pid_t ret=waitpid(-pids[0],&status,WUNTRACED|WCONTINUED);
                        if(ret==-1)
                        {
                            if(errno==EINTR)
                            {
                                continue;
                            }
                            perror("waitpid");
                            break;
                        }
                        //pid查找代码
                        int i;
                        for(i=0;i<created;i++)
                        {
                            if(pids[i]==ret)
                            {
                                break;
                            }
                        }
                        if(i==created)
                        {
                            continue;
                        }
                        if(WIFSTOPPED(status))
                        {
                            states[i]=1;
                        }else if(WIFEXITED(status)||WIFSIGNALED(status))
                        {
                            states[i]=2;
                        }else if(WIFCONTINUED(status))
                        {
                            states[i]=0;
                        }
                        int run=0;//是否还有运行中的进程
                        int stop=0;//是否至少有一个暂停的进程
                        for(int j=0;j<created;j++)
                        {
                            if(states[j]==0)
                            {
                                run=1;
                            }else if(states[j]==1)
                            {
                                stop=1;
                            }
                        }
                        if(run==0)
                        {
                            finish=1;
                        }
                        jobstop=stop;
                    }
                        if(forgiven)
                        {
                            if(jobstop)
                            {
                                if(job_count<100)
                                {
                                    jobs[job_count].pgid=pids[0];
                                    jobs[job_count].process_count=created;
                                    for(int j=0;j<created;j++)
                                    {
                                        jobs[job_count].pids[j]=pids[j];
                                        jobs[job_count].states[j]=states[j];
                                    }
                                    snprintf(jobs[job_count].command,sizeof(jobs[job_count].command),"%s",original_command);
                                    job_count++;
                                }else {
                                    printf("作业表满了\n");
                                }
                                printf("前台作业已经暂停\n");
                            }
                            if(tcsetpgrp(STDIN_FILENO,shell_pgid)==-1)
                            {
                                perror("tcsetpgrp");
                            }
                        }
                continue;
        }
        char filename[100]="";//保存输出文件名
        char input_filename[100]="";//保存输入文件名
        int has_input=0;
        int has_output=0;
        int append=0;//判断是追加重定向还是普通覆盖重定向，普通为0，追加为1
        char *input_redirect=strchr(command,'<');//判断输入重定向位置
        char *redirect=strchr(command,'>');//判断输出重定向位置
        if(input_redirect!=NULL)
        {
            char *input_start=input_redirect+1;
            while(*input_start==' '||*input_start=='\t')
            {
                input_start++;
            }
            size_t input_len=strcspn(input_start," >\t\n");
            if(input_len==0||input_len>=sizeof(input_filename))
            {
                printf("输入文件名无效\n");
                continue;
            }
            strncpy(input_filename,input_start,input_len);
            input_filename[input_len]='\0';
            has_input=1;

        }
        if(redirect!=NULL)
        {
            if(redirect[1]=='>')
            {
                append=1;
            }
            char *output_start;
            if(append==1)
            {
                output_start=redirect+2;
            }else {
                output_start=redirect+1;
            }
            while(*output_start==' '||*output_start=='\t')
            {
                output_start++;
            }
            size_t output_len=strcspn(output_start," <>\t\n");
            if(output_len==0||output_len>=sizeof(filename))
            {
                printf("输出文件名无效\n");
                continue;
            }
            strncpy(filename,output_start,output_len);
            filename[output_len]='\0';
            has_output=1;
        }
        char *first_redirect = NULL;

           if(input_redirect != NULL && redirect != NULL)
             {
             first_redirect = input_redirect < redirect
                     ? input_redirect : redirect;
             }
else if(input_redirect != NULL)
{
    first_redirect = input_redirect;
}
else if(redirect != NULL)
{
    first_redirect = redirect;
}
int input_count=0;
int output_count=0;
for(char *p=command;*p!='\0';p++)
{
    if(*p=='<')
    {
        input_count++;
    }else if(*p=='>')
    {
        output_count++;
        if(p[1]=='>')
        {
            p++;
        }
    }
}
if(input_count>1)
{
    printf("输入重定向不能重复\n");
    continue;
}
if(output_count>1)
{
    printf("输出重定向不能重复\n");
    continue;
}
if(first_redirect != NULL)
{
    *first_redirect = '\0';
}
        char *argv[100];
        int i=0;
        char *token=strtok(command," \t\n");
        while(token!=NULL)
        {
            if(i>=99)
            {
                break;
            }
            argv[i]=token;
            i++;
            token=strtok(NULL," \t\n");
        }
        argv[i]=NULL;
        if(i==0)
        {
            continue;
        }
        if(strcmp(argv[0],"jobs")==0)
        {
            for(int j=0;j<job_count;j++)
            {
                int run=0;
                int stop=0;
                for(int k=0;k<jobs[j].process_count;k++)
                {
                    if(jobs[j].states[k]==0)
                    {
                        run=1;
                    }else if(jobs[j].states[k]==1)
                    {
                        stop=1;
                    }
                }
                if(run)
                {
                    printf("[%d]Running    %s\n",j+1,jobs[j].command);
                }else if(stop)
                {
                    printf("[%d]Stopped    %s\n",j+1,jobs[j].command);
                }
            }
            continue;
        }
        if(strcmp(argv[0],"fg")==0)
        {
            if(argv[1]==NULL)
            {
                printf("用法错误\n");
                continue;
            }
            int job_id=atoi(argv[1]+1);
            if(job_id<1||job_id>job_count)
            {
                printf("fg:无效作业编号\n");
                continue;
            }
            int index=job_id-1;
            pid_t pgid=jobs[index].pgid;
            printf("作业进程组id:%d\n",pgid);
            if(tcsetpgrp(STDIN_FILENO,pgid)==-1)
            {
                perror("tcsetpgrp");
                continue;
            }
            if(kill(-pgid,SIGCONT)==-1)
            {
                perror("kill");
                tcsetpgrp(STDIN_FILENO,shell_pgid);
                continue;
            }
            for(int j=0;j<jobs[index].process_count;j++)
            {
                if(jobs[index].states[j]==1)
                {
                    jobs[index].states[j]=0;
                }
            }
            int finish=0;
            while(!finish)
            {
                int status;
                pid_t ret=waitpid(-pgid,&status,WUNTRACED|WCONTINUED);
                if(ret==-1)
                {
                    if(errno==EINTR)
                    {
                        continue;
                    }
                    perror("waitpid");
                    break;
                }
                int j;
                for(j=0;j<jobs[index].process_count;j++)
                {
                    if(jobs[index].pids[j]==ret)
                    {
                        break;
                    }
                }
                if(j==jobs[index].process_count)
                {
                    continue;
                }
                if(WIFSTOPPED(status))
                {
                    jobs[index].states[j]=1;
                }else if(WIFEXITED(status)||WIFSIGNALED(status))
                {
                    jobs[index].states[j]=2;
                }else if(WIFCONTINUED(status))
                {
                    jobs[index].states[j]=0;
                }
                int run=0;
                for(int k=0;k<jobs[index].process_count;k++)
                {
                    if(jobs[index].states[k]==0)
                    {
                        run=1;
                    }
                }
                if(run==0)
                {
                    finish=1;
                }
            }
            if(tcsetpgrp(STDIN_FILENO,shell_pgid)==-1)
            {
                perror("tcsetpgrp");
            }
            //检查作业中的进程是否全部结束
            int all_done=1;
            for(int j=0;j<jobs[index].process_count;j++)
            {
                if(jobs[index].states[j]!=2)
                {
                    all_done=0;
                    break;
                }
            }
            //如果全部结束，从作业表中删除
            if(all_done)
            {
                for(int j=index;j<job_count-1;j++)
                {
                    jobs[j]=jobs[j+1];
                }
                job_count--;
            }
            printf("作业编号:%d\n",job_id);
            continue;
        }
        if(strcmp(argv[0],"bg")==0)
        {
            if(argv[1]==NULL)
            {
                printf("bg用法错误\n");
                continue;
            }
            int job_id=atoi(argv[1]+1);
            if(job_id<1||job_id>job_count)
            {
                printf("bg作业编号无效\n");
                continue;
            }
            int index=job_id-1;
            pid_t pgid=jobs[index].pgid;
            kill(-pgid,SIGCONT);
            for(int j=0;j<jobs[index].process_count;j++)
            {
                if(jobs[index].states[j]==1)
                {
                    jobs[index].states[j]=0;
                }
            }
            continue;
        }
        if(strcmp(argv[0],"exit")==0)
        {
            break;
        }
        if(strcmp(argv[0],"cd")==0)
        {
            if(argv[1]!=NULL&&argv[2]!=NULL)
            {
                printf("cd:参数过多\n");
                continue;
            }
            if(argv[1]!=NULL&&strcmp(argv[1],"-")==0)
            {
                if(old_path[0]=='\0')
                {
                    printf("cd:没有之前的工作目录\n");
                    continue;
                }
                if(getcwd(temp_path,sizeof(temp_path))==NULL)
                {
                    perror("getcwd");
                    continue;
                }
                if(chdir(old_path)==-1)
                {
                    perror("cd");
                    continue;
                }
                printf("%s\n",old_path);
                strcpy(old_path,temp_path);
                continue;
            }
            char *target;
            if(argv[1]==NULL)
            {
                target=getenv("HOME");
                if(target==NULL)
                {
                    printf("HOME环境变量不存在\n");
                    continue;
                }
            }else {
                target=argv[1];
            }
            if(getcwd(old_path,sizeof(old_path))==NULL)
            {
                perror("getcwd");
                continue;
            }
            if(chdir(target)==-1)
            {
                perror("cd");
                continue;
            }
            continue;
        }
        pid_t pid=fork();
        if(pid<0)
        {
            perror("fork");
            exit(EXIT_FAILURE);
        }else if(pid==0)
        {
            if(setpgid(0,0)==-1)
            {
                perror("setpgid child");
                _exit(1);
            }
            struct sigaction sa_child;
            sa_child.sa_handler=SIG_DFL;
            sigemptyset(&sa_child.sa_mask);
            sa_child.sa_flags=0;
            if(sigaction(SIGINT,&sa_child,NULL)==-1)
            {
                perror("sigaction child");
                _exit(1);
            }
            if(sigaction(SIGTSTP,&sa_child,NULL)==-1)
            {
                perror("sigaction");
                _exit(1);
            }
            if(has_input)
            {
                int fd=open(input_filename,O_RDONLY);
                if(fd==-1)
                {
                    perror("open");
                    _exit(1);
                }
                if(dup2(fd,STDIN_FILENO)==-1)
                {
                    perror("dup2");
                    close(fd);
                    _exit(1);
                }
                close(fd);
            }
            if(has_output)
            {
                int flags;
                if(append==1)
                {
                    flags=O_WRONLY|O_CREAT|O_APPEND;
                }else {
                    flags=O_WRONLY|O_CREAT|O_TRUNC;
                }
                int fd=open(filename,flags,0644);
                if(fd==-1)
                {
                    perror("open");
                    _exit(1);
                }
                if(dup2(fd,STDOUT_FILENO)==-1)
                {
                    perror("dup2");
                    close(fd);
                    _exit(1);
                }
                close(fd);
            }
            execvp(argv[0],argv);
            perror("execvp");
            _exit(127);
        }else if(pid>0)
        {
            if(setpgid(pid,pid)==-1)
            {
                perror("setpgid parent");
            }
            if(background)
            {
                if(job_count<100)
                {
                    jobs[job_count].pgid=pid;
                    jobs[job_count].pids[0]=pid;
                    jobs[job_count].process_count=1;
                    jobs[job_count].states[0]=0;
                    snprintf(jobs[job_count].command,sizeof(jobs[job_count].command),"%s",original_command);
                    job_count++;
                    printf("[%d] %d\n",job_count,pid);
                }else {
                    printf("作业表已满\n");
                }
                continue;
            }
            if(tcsetpgrp(STDIN_FILENO,pid)==-1)
            {
                perror("tcssetpgrp child");
            }
            int status;
            pid_t ret=waitpid(pid,&status,WUNTRACED);
            if(ret==-1)
            {
                perror("waitpid");
            }else if(WIFSTOPPED(status))
            {
                if(job_count<100)
                {
                    jobs[job_count].pgid=pid;
                    jobs[job_count].pids[0]=pid;
                    jobs[job_count].process_count=1;
                    jobs[job_count].states[0]=1;
                    snprintf(jobs[job_count].command,sizeof(jobs[job_count].command),"%s",original_command);
                    job_count++;
                }
                printf("前台作业暂停\n");
            }else if(job_count>=100)
            {
                printf("作业表满了\n");
            }
            if(tcsetpgrp(STDIN_FILENO,shell_pgid)==-1)
            {
                perror("tcsetpgrp shell");
            }
        }
    }
    return 0;
}