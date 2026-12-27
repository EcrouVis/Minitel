#ifndef AUDIO_INTERFACE_H
#define AUDIO_INTERFACE_H
class AudioOutput{
	public:
		virtual void AudioIn(float s)=0;
};

class AudioInterface{
	public:
		void setAudioOutput(AudioOutput* ao){
			this->out=ao;
		}
		void AudioIn(float s){
			if (this->out!=NULL){
				this->out->AudioIn(s);
			}
		}
	private:
		AudioOutput* out=NULL;
};
#endif