#import <Foundation/Foundation.h>
#include "Movie.hpp"
#include "Mixer.hpp"
#include <chrono>
#include <iostream>
#include <cassert>
#include <thread>
#include <unistd.h>
using namespace tide;
namespace fs=std::filesystem;
int main(){
    @autoreleasepool {
        try{
            auto folder=fs::path("Build")/fmt("encoder-%d",getpid());
            if(!fs::create_directory(folder))throw std::runtime_error("Test folder already exists");
            Offscreen gl;
            Target target;target.init(640,360,false,false,false);
            for(int rate:{60,30}){
                const int total=rate==60?600:150;
                const int chunk=soundHz/rate;
                auto file=folder/fmt("test-%d.mov",rate);
                std::vector<float> pcm(size_t(total)*chunk*2);
                auto mixer=std::make_unique<Mixer>();mixer->prepare("Resources");
                AudioScene drive;drive.motor=1;drive.velocity=.85f;drive.gain=1;drive.effects=.5f;
                if(rate==60)for(int i=0;i<total;i++){
                    float a=i/float(total);
                    drive.throttle=a;drive.velocity=.35f+a*.53f;
                    mixer->push(drive);mixer->render(pcm.data()+size_t(i)*chunk*2,chunk);
                }
                MovieWriter movie(file,640,360,rate,2000000);
                assert(!movie.ready());
                movie.soundtrack(pcm);
                auto start=std::chrono::steady_clock::now();
                while(!movie.finished()){
                    if(std::chrono::steady_clock::now()-start>std::chrono::seconds(70))throw std::runtime_error("Encoder did not finish");
                    if(movie.frames()<total&&movie.ready()){
                        float a=movie.frames()/float(total);
                        target.bind();glClearColor(a,.23f,.4f,1);glClear(GL_COLOR_BUFFER_BIT);
                        glEnable(GL_SCISSOR_TEST);glScissor(int(500*a),193,140,116);
                        glClearColor(1,.8f,.45f,1);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
                        movie.append(target.fbo);
                        if(movie.frames()==total)movie.close();
                    }else std::this_thread::sleep_for(std::chrono::milliseconds(3));
                }
                assert(movie.frames()==total&&movie.finished()&&fs::file_size(file)>4000);
                auto size=fs::file_size(file);
                bool protectedFile=false;
                try{MovieWriter duplicate(file,640,360,rate);}
                catch(const std::runtime_error&){protectedFile=true;}
                assert(protectedFile&&fs::file_size(file)==size);
                auto canceled=folder/"cancel.mov";
                {
                    MovieWriter cancel(canceled,640,360,rate);
                    cancel.soundtrack(pcm);
                    if(cancel.ready())cancel.append(target.fbo);
                    bool rejected=false;
                    try{cancel.close();}catch(const std::runtime_error&){rejected=true;}
                    assert(rejected);
                }
                assert(!fs::exists(canceled));
                std::cout<<"OK "<<total<<" frames "<<file.string()<<"\n";
            }
            assert(std::distance(fs::directory_iterator(folder),fs::directory_iterator{})==2);
            return 0;
        }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
    }
}
