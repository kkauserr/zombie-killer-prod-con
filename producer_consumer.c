
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/semaphore.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/sched/signal.h>
#include <linux/cred.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jameela Kauser");
MODULE_DESCRIPTION("Zombie Killer Producer-Consumer Kernel Module");

static int prod = 1;
static int cons = 1;
static int size = 1;
static int uid = -1;

module_param(prod, int, 0644);
module_param(cons, int, 0644);
module_param(size, int, 0644);
module_param(uid, int, 0644);

static struct semaphore empty, full, mutex;
static struct task_struct *producer_thread;
static struct task_struct **consumer_threads;
static struct task_struct **buffer;
static int fill = 0, use=0;
static int stop_flag=0;

static void put(struct task_struct *task)
{
buffer[fill]=task;
fill=(fill+1)%size;
}

static struct task_struct *get(void)
{
struct task_struct *task = buffer[use];
use=(use+1)%size;
return task;
}

static int producer_function(void *data) {
while (!kthread_should_stop()) {
struct task_struct *p;
for_each_process(p)
{
if(p->cred->uid.val !=uid)
continue;
if(p->exit_state & EXIT_ZOMBIE)
{
down(&empty);
down(&mutex);
put(p);
printk(KERN_INFO "[Producer-1] has produced a zombie process with pid %d and parent pid %d\n", p->pid,
p->real_parent->pid);
up(&mutex);
up(&full);
}
}
msleep(250);
}
return 0;
}

static int consumer_function(void *data) {
int id= *(int *)data;
kfree(data);
while (1)
{
if(kthread_should_stop())
break;
if(down_interruptible(&full))
break;
if(down_interruptible(&mutex))
{
up(&full);
break;
}

struct task_struct *zombie = get();
if(!zombie || !pid_alive(zombie) || !(zombie->exit_state & EXIT_ZOMBIE))
{
up(&mutex);
up(&empty);
continue;
}
struct task_struct *parent = zombie->real_parent;
if(!parent || !(pid_alive(parent)))
{
up(&mutex);
up(&empty);
continue;
}
pid_t ppid=parent->pid;
up(&mutex);
up(&empty);
kill_pid(parent->thread_pid, SIGKILL, 0);
printk(KERN_INFO "[Consumer-%d] has consumed a zombie process with pis %d and parent pid %d\n", id, zombie->pid, 
ppid);
}
return 0;
}

static int __init producer_consumer_init(void);
static void __exit producer_consumer_exit(void);

module_init(producer_consumer_init);
module_exit(producer_consumer_exit);

static int __init producer_consumer_init(void) {
int i;
if(prod!=1 || cons <=0 || size <=0 || uid <0)
{
printk(KERN_ALERT "Invalid parameters. prod must be 1, cons>0, size>0, uid>-0\n");
return -EINVAL;
}
buffer = kmalloc_array(size, sizeof(struct task_struct *), GFP_KERNEL);
consumer_threads=kmalloc_array(cons, sizeof(struct task_struct *), GFP_KERNEL);
if(!buffer || !consumer_threads)
{
printk(KERN_ALERT "Memory allocation failed.\n");
return -ENOMEM;
}
sema_init(&empty, size);
sema_init(&full, 0);
sema_init(&mutex, 1);
producer_thread=kthread_run(producer_function, NULL, "Producer-1");
for(i=0; i<cons; i++)
{
int *id=kmalloc(sizeof(int), GFP_KERNEL);
*id=i+1;
consumer_threads[i]=kthread_run(consumer_function, id, "Consumer-%d", *id);
}
printk(KERN_INFO "Zombie Killer  module loaded\n");
return 0;
}
static void __exit producer_consumer_exit(void) {
int i;
stop_flag=1;
if(producer_thread)
kthread_stop(producer_thread);
for(i=0; i<cons; i++)
{
up(&full);
}

for(i=0; i<cons;i++) {
if(consumer_threads[i])
 kthread_stop(consumer_threads[i]);
}
kfree(buffer);
kfree(consumer_threads);

printk(KERN_INFO "Zombie Killer module unloaded\n");
}
