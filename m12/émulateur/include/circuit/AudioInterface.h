#ifndef AUDIO_INTERFACE_H
#define AUDIO_INTERFACE_H
class AudioOutput{
	public:
		virtual void AudioIn(float speaker, float handset, float buzzer)=0;
};

class AudioInterface{
	public:
		void setAudioOutput(AudioOutput* ao){
			this->out=ao;
		}
		void AudioIn(float speaker, float handset, float buzzer){
			if (this->out!=NULL){
				this->out->AudioIn(speaker, handset, buzzer);
			}
		}
	private:
		AudioOutput* out=NULL;
};
#endif