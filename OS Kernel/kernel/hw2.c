//
// Created by UPDATE on 14/07/2024.
//
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/init_task.h>


asmlinkage long sys_hello(void) {
 printk("Hello, World!\n");
 return 0;
}

asmlinkage long sys_set_weight(int weight) {
if(weight<0)
{
	return -EINVAL;

}
current->weight=weight;
 return 0;
}

asmlinkage long sys_get_weight(void) {
 return current->weight;
}

asmlinkage long sys_get_path_sum(pid_t target){
    struct task_struct *task;
    struct task_struct *current_task = current;
    long sum = 0;

    
    task = find_task_by_vpid(target);
    if (!task) {
        return -ECHILD;  
    }

    
    while (task && task->pid != 0 ) {
        if (task == current_task) {
            break;
        }
        task = task->real_parent;
    }

    if (!task || task->pid == 0) {
        return -ECHILD;  
    }

    task = find_task_by_vpid(target);
    while (task && task->pid != 0 ) {
        sum += task->weight;  
        if (task == current_task) {
            break;
        }
        task = task->real_parent;
    }

    return sum;
}

asmlinkage long sys_get_heaviest_sibling(void) {
    struct task_struct *current_task = current;
    struct task_struct *parent_task = current_task->real_parent;
    struct task_struct *sibling;
    struct list_head *list;

    pid_t heaviest_pid = current_task->pid;
    long heaviest_weight = current_task->weight; // Assuming task->weight gives the weight of the task

    list_for_each(list, &parent_task->children) {
        sibling = list_entry(list, struct task_struct, sibling);
        if (sibling->weight > heaviest_weight || 
            (sibling->weight == heaviest_weight && sibling->pid < heaviest_pid)) {
            heaviest_weight = sibling->weight;
            heaviest_pid = sibling->pid;
        }
    }

    return heaviest_pid;
}


