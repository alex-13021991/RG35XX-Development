#include "rg_sdk_abi.h"
#include <iostream>
#include <vector>
#include <filesystem>
#include <stdexcept>
int main(){std::vector<std::string> v={"C++17","PowerVR SDK"};try{throw std::runtime_error("exceptions OK");}catch(const std::exception&e){std::cout<<v.at(0)<<" "<<v.at(1)<<" "<<e.what()<<" cwd="<<std::filesystem::current_path()<<" time_t="<<sizeof(time_t)<<" off_t="<<sizeof(off_t)<<"\n";}return 0;}
