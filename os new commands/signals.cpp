#include <iostream>
#include <signal.h>
#include "signals.h"
#include "Commands.h"

using namespace std;



void ctrlCHandler(int sig_num) {
    SmallShell& smash=SmallShell::getInstance();
    std::cout<< "smash: got ctrl-C"<<std::endl;
    if(smash.mCurrentFg== nullptr){
        return;
    }
    if(kill(smash.mCurrentFg->mPid,SIGTERM) ==-1){
        perror("smash error: kill failed");
        return;
    }
    auto it=smash.mpJobsList->GetJobByPid(smash.mCurrentFg->mPid);
    if(it != nullptr){
        it->mJobStatus=finished;
    }
    std::cout<<"smash: process "<<smash.mCurrentFg->mPid<<" was killed" << std::endl;
    smash.mCurrentFg->mJobStatus=finished;
    smash.mCurrentFg=nullptr;
    return;

}


