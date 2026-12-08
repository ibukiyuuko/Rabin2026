#pragma comment(lib, "winmm")
#include "custom_time.h"
#include "profile.h"
#include <chrono>
#include <thread>
using namespace std::literals;

void update(){ std::this_thread::sleep_for(200ms); }
void render(){
    std::this_thread::sleep_for(400ms);

} //TODO: new file

int main(){
    InitTime();
    profile::Init();
    while(true){
        profile::Begin("Main Game Loop");
        update();
        profile::Begin("Graphics");
        render();
        profile::End("Graphics");
        profile::End("Main Game Loop");

        profile::DrawOutput(); // stop the clock and calculate all timings
    }
    return 0;
}