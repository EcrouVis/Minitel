#ifndef VIDEO_INTERFACE_H
#define VIDEO_INTERFACE_H
class VideoOutput{
	public:
		virtual unsigned char* VideoChangeIn(unsigned char* v)=0;
		virtual void PowerChangeIn(bool b)=0;
};

class VideoInterface{
	public:
		void setVideoOutput(VideoOutput* vo){
			this->out=vo;
		}
		unsigned char* VideoChangeIn(unsigned char* v){
			if (this->out!=NULL){
				v=this->out->VideoChangeIn(v);
			}
			return v;
		}
		void PowerChangeIn(bool b){
			if (this->out!=NULL){
				this->out->PowerChangeIn(b);
			}
		}
	private:
		VideoOutput* out=NULL;
};
#endif