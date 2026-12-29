#ifndef BUZZERFILTER_H
#define BUZZERFILTER_H
#include <atomic>
#include <cmath>
#include "compiler/macros.h"
class BuzzerFilter{
	public:
		BuzzerFilter(unsigned long Fc){
			this->Fc=Fc;
		}
		float filter(float s){
			this->lastSample+=this->a*(s-this->lastSample);
			return this->lastSample;
		}
		void setSampleRate(unsigned long Fs){
			float d=2*M_PI*((float)this->Fc)/((float)Fs);
			this->a=d/(d+1);
		}
	private:
		unsigned long Fc;
		float a=0;
		float lastSample=0;
};
#endif