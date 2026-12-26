#ifndef CRTBUFFER_H
#define CRTBUFFER_H

#include <mutex>
#include <atomic>
#include <functional>
#include <cstring>

#include "circuit/TS9347.h"

class CRTBuffer{
	public:
		unsigned char* VideoChangeIn(unsigned char* v){
			if (memcmp(this->pFrameRead,v,VIDEO_FRAME_SIZE)){
				v=this->pFrameRead.exchange(v,std::memory_order_release);
				this->sendSignal();
			}
			return v;
		}
		void CRTPowerChangeIn(bool b){
			this->power.store(b,std::memory_order_relaxed);
		}
		void subscribeSignal(std::function<void()> f){
			this->sendSignal=f;
		}
		
		unsigned char* getVideoFrame(unsigned char* v){
			v=this->pFrameRead.exchange(v,std::memory_order_acquire);
			
			if (!this->power.load(std::memory_order_relaxed)) memset(v,0,VIDEO_FRAME_SIZE*sizeof(unsigned char));
			return v;
		}
	private:
		unsigned char frame[VIDEO_FRAME_SIZE];
		std::atomic<unsigned char*> pFrameRead=frame;
		std::function<void()> sendSignal=[](){};
		
		std::atomic_bool power=false;
		
};

#endif