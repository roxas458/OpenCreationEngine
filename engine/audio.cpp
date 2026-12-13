// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/runtime.hpp"
#include <AL/al.h>
#include <AL/alc.h>
#include <array>
#include <cmath>
#include <stdexcept>
#include <thread>
#include <chrono>
namespace oce {
void audio_smoke(bool play){
    struct Audio {
        ALCdevice* device=alcOpenDevice(nullptr);
        ALCcontext* context=nullptr;
        ALuint buffer=0,source=0;
        ~Audio(){
            if(context){
                if(alcGetCurrentContext()==context){
                    if(source)alDeleteSources(1,&source);
                    if(buffer)alDeleteBuffers(1,&buffer);
                    alcMakeContextCurrent(nullptr);
                }
                alcDestroyContext(context);
            }
            if(device)alcCloseDevice(device);
        }
    } a;
    if(!a.device)throw std::runtime_error("OpenAL device unavailable");
    a.context=alcCreateContext(a.device,nullptr);
    if(!a.context||!alcMakeContextCurrent(a.context))throw std::runtime_error("OpenAL context failed");
    std::array<ALshort,2400> pcm{};
    for(std::size_t i=0;i<pcm.size();++i)
        pcm[i]=static_cast<ALshort>(1000*std::sin(6.283185307*440*i/24000.0));
    alGenBuffers(1,&a.buffer);alGenSources(1,&a.source);
    alBufferData(a.buffer,AL_FORMAT_MONO16,pcm.data(),static_cast<ALsizei>(pcm.size()*sizeof(ALshort)),24000);
    alSourcei(a.source,AL_BUFFER,static_cast<ALint>(a.buffer));
    alSourcePlay(a.source);
    if(alGetError()!=AL_NO_ERROR)throw std::runtime_error("OpenAL playback setup failed");
    if(play)std::this_thread::sleep_for(std::chrono::milliseconds(130));
}
}
