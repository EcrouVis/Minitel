#include "circuit/CPLD.h"

//#define timegm _mkgmtime
//using namespace std;

///////////////////////////////////////////////////////////////////////
//timegm is non standard -> fix to implement timegm
// Algorithm: http://howardhinnant.github.io/date_algorithms.html
int days_from_epoch(int y, int m, int d)
{
    y -= m <= 2;
    int era = y / 400;
    int yoe = y - era * 400;                                   // [0, 399]
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;  // [0, 365]
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;           // [0, 146096]
    return era * 146097 + doe - 719468;
}

// It  does not modify broken-down time
time_t timegm(struct tm const* t)     
{
    int year = t->tm_year + 1900;
    int month = t->tm_mon;          // 0-11
    if (month > 11)
    {
        year += month / 12;
        month %= 12;
    }
    else if (month < 0)
    {
        int years_diff = (11 - month) / 12;
        year -= years_diff;
        month += 12 * years_diff;
    }
    int days_since_epoch = days_from_epoch(year, month + 1, t->tm_mday);

    return 60 * (60 * (((time_t)24) * days_since_epoch + t->tm_hour) + t->tm_min) + t->tm_sec;
}
///////////////////////////////////////////////////////////////////////

const std::tm* MBSL_4000FH5_5::getDate(){
	std::tm* date=NULL;
	std::time_t ts=std::time(NULL);
	if (ts<0) return &(this->default_date);//TODO: handle this case better / avoid crash on Windows XP 32bit
	if (this->OS_RTC.load(std::memory_order_relaxed)) date=std::localtime(&ts);
	else{
		ts+=this->diff_time;
		date=std::gmtime(&ts);
	}
	if (date==NULL) return &(this->default_date);
	return date;
}

void MBSL_4000FH5_5::setDateMin(unsigned char data){
	std::time_t ts=std::time(NULL);
	if (ts<0) return;
	ts+=this->diff_time;
	std::tm* date=std::gmtime(&ts);
	if (date==NULL) return;
	date->tm_min=this->BCD2D(data);
	this->diff_time+=std::difftime(timegm(date),ts);
}

void MBSL_4000FH5_5::setDateHour(unsigned char data){
	std::time_t ts=std::time(NULL);
	if (ts<0) return;
	ts+=this->diff_time;
	std::tm* date=std::gmtime(&ts);
	if (date==NULL) return;
	date->tm_hour=this->BCD2D(data);
	this->diff_time+=std::difftime(timegm(date),ts);
}

void MBSL_4000FH5_5::setDateDay(unsigned char data){
	std::time_t ts=std::time(NULL);
	if (ts<0) return;
	ts+=this->diff_time;
	std::tm* date=std::gmtime(&ts);
	if (date==NULL) return;
	date->tm_mday=this->BCD2D(data);
	this->diff_time+=std::difftime(timegm(date),ts);
}

void MBSL_4000FH5_5::setDateMonth(unsigned char data){
	std::time_t ts=std::time(NULL);
	if (ts<0) return;
	ts+=this->diff_time;
	std::tm* date=std::gmtime(&ts);
	if (date==NULL) return;
	date->tm_mon=this->BCD2D(data)-1;
	this->diff_time+=std::difftime(timegm(date),ts);
}

void MBSL_4000FH5_5::setDateYearLow(unsigned char data){
	std::time_t ts=std::time(NULL);
	if (ts<0) return;
	ts+=this->diff_time;
	std::tm* date=std::gmtime(&ts);
	if (date==NULL) return;
	date->tm_year=(date->tm_year/100)*100+this->BCD2D(data);
	this->diff_time+=std::difftime(timegm(date),ts);
}

void MBSL_4000FH5_5::setDateYearHigh(unsigned char data){
	std::time_t ts=std::time(NULL);
	if (ts<0) return;
	ts+=this->diff_time;
	std::tm* date=std::gmtime(&ts);
	if (date==NULL) return;
	date->tm_year=(date->tm_year%100)+this->BCD2D(data)*100-1900;
	this->diff_time+=std::difftime(timegm(date),ts);
}

void MBSL_4000FH5_5::DChangeIn(unsigned char d){
	this->data=d;
}
void MBSL_4000FH5_5::ALEChangeIn(bool b){
	if ((!b)&&this->ALE){
		this->address=this->data;
		this->sendAL(this->data);
	}
	this->ALE=b;
}
void MBSL_4000FH5_5::nOEChangeIn(bool b){
	if((!b)&&this->nOE&&(!this->nCS)) {//to uc
		this->CPLD2UC();
	}
	this->nOE=b;
}
void MBSL_4000FH5_5::nWEChangeIn(bool b){
	if(b&&(!this->nWE)&&(!this->nCS)){//from uc
		this->UC2CPLD();
	}
	this->nWE=b;
}
void MBSL_4000FH5_5::nCSChangeIn(bool b){
	this->nCS=b;
	this->sendnCSRAM(!b);
}
void MBSL_4000FH5_5::WATCHDOGChangeIn(bool b){
	if (b&&!this->WATCHDOG){
		this->sendPIO(this->IO);
		this->RST_out=true;
		this->sendRST(this->RST_out);
	}
	if(this->WATCHDOG&&!b){
		this->RST_out=true;
		this->sendRST(this->RST_out);
		this->RST_div=0;
	}
	this->WATCHDOG=b;
}

void MBSL_4000FH5_5::subscribenCSRAM(std::function<void(bool)> f){
	this->sendnCSRAM=f;
}
void MBSL_4000FH5_5::subscribeAL(std::function<void(unsigned char)> f){
	this->sendAL=f;
}
void MBSL_4000FH5_5::subscribeD(std::function<void(unsigned char)> f){
	this->sendD=f;
}
void MBSL_4000FH5_5::subscribePIO(std::function<void(unsigned char)> f){
	this->sendPIO=f;
}
void MBSL_4000FH5_5::subscribeRST(std::function<void(bool)> f){
	this->sendRST=f;
}

void MBSL_4000FH5_5::subscribeSerial(std::function<void(bool)> f){
	this->sendSerial=f;
}

void MBSL_4000FH5_5::serialChangeIn(bool b){
	if ((!b)&&this->S_in&&this->S_in_step==0) this->S_in_step=1;
	this->S_in=b;
}

void MBSL_4000FH5_5::CLKTickIn9600Hz(){
	constexpr unsigned char step[8]={1,4,8,16,32,64,0,0};
	this->S_out_div+=step[this->SCON&0x07];
	this->S_in_div+=step[(this->SCON>>3)&0x07];
	if (this->S_out_div>=128){
		this->S_out_div-=128;
		this->updateTx();
	}
	if (this->S_in_div>=128){
		this->S_in_div-=128;
		this->updateRx();
	}
	
	if (this->RST_out&&!this->WATCHDOG){
		this->RST_div++;
		if (this->RST_div>=1248){//130ms
			this->RST_div=0;
			this->RST_out=false;
			this->sendRST(this->RST_out);
		}
	}
	
	this->checkRTCChange();
}

void MBSL_4000FH5_5::updateRx(){
	if (this->S_in_step>0){
		switch (this->S_in_step){
			case 1:this->S_in_step++;break;
			
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:this->SBUF_in_tmp=(this->SBUF_in_tmp>>1)|(this->S_in?0x80:0);this->S_in_step++;break;
			
			case 10:
				this->SBUF_in=this->SBUF_in_tmp;
				if ((bool)(this->STATUS&(1<<5))){
					this->STATUS|=0x02;
				}
				else this->STATUS&=~0x02;
				if (!this->S_in) this->STATUS|=0x01;
				else this->STATUS&=~0x01;
				this->STATUS|=1<<5;
				this->S_in_step=0;
				break;
				
		}
	}
}

void MBSL_4000FH5_5::updateTx(){
	if (this->S_out_step>0){
		switch (this->S_out_step){
			case 1:this->sendSerial(false);this->S_out_step++;break;
			
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
				this->sendSerial((bool)(this->SBUF_out&1));
				this->SBUF_out=this->SBUF_out>>1;
				this->S_out_step++;
				break;
			
			case 10:
				this->sendSerial(true);
				this->S_out_step=0;
				this->STATUS|=0x08;
				break;
		}
	}
}

void MBSL_4000FH5_5::checkRTCChange(){
	const std::tm* date=this->getDate();
	unsigned char mins=(unsigned char)date->tm_min;
	if (mins!=this->old_mins){
		this->old_mins=mins;
		this->STATUS|=1<<6;
	}
}

unsigned char MBSL_4000FH5_5::D2BCD(unsigned char D){
	D=D%100;
	return (D%10)|((D/10)<<4);
}
unsigned char MBSL_4000FH5_5::BCD2D(unsigned char BCD){
	return (BCD&0x0F)+(BCD>>4)*10;
}

void MBSL_4000FH5_5::UC2CPLD(){
	switch(this->address){
		case 0x50://serial buffer out
			//printf("to keyboard %02X\n",this->data);
			this->STATUS&=~0x08;
			this->SBUF_out=this->data;
			this->S_out_step=1;
			break;
		case 0x51://SCON
			if (this->data&0x80){
				this->SCON=0x80;
				this->STATUS&=0xD0;
				this->SBUF_in=0;//clearing SBUF takes time in reality
				this->S_in_step=0;
				this->S_out_step=0;
				this->sendSerial(true);
			}
			else{
				this->SCON=this->data;
				if (((bool)(this->data&0x40))&&(this->data&0x07)<6){
					this->STATUS|=0x04;
					if (this->S_out_step==0) this->STATUS|=0x08;
				}
				else{
					this->S_out_step=0;
					this->STATUS&=~0x0C;
				}
			}
			break;
		case 0x70:
		// 0: MC/nBC 
		// 1: modem/nDMTF 
		// 2: enable comunication to keyboard and reset keyboard
		// 3: watchdog timer kick in
		// 4: close modem line
		// 5: enable CRT 
		// 6: M/V - power to DIN plug
		// 7: NC
			//printf("to CPLD IO %02X\n",this->data);
			this->IO=this->data|0x80;
			this->sendPIO(this->IO);
			break;
		case 0x40:
			this->setDateMin(this->data);
			break;
		case 0x41:
			this->setDateHour(this->data);
			break;
		case 0x42:
			this->setDateDay(this->data);
			break;
		case 0x43:
			this->setDateMonth(this->data);
			break;
		case 0x44:
			this->setDateYearLow(this->data);
			break;
		case 0x45:
			this->setDateYearHigh(this->data);
			break;
		default:
			break;
	}
}

void MBSL_4000FH5_5::CPLD2UC(){
	switch(this->address){
		case 0x50://serial buffer in
			this->sendD(this->SBUF_in);
			this->STATUS&=~(1<<5);
			break;
		case 0x51://STATUS
			this->sendD(this->STATUS);
			this->STATUS&=0x3C;
			break;
		case 0x40://Minutes BCD format
			this->sendD(this->D2BCD((unsigned char)this->getDate()->tm_min));
			break;
		case 0x41://Hours BCD format
			this->sendD(this->D2BCD((unsigned char)this->getDate()->tm_hour));
			break;
		case 0x42://Day BCD format
			this->sendD(this->D2BCD((unsigned char)this->getDate()->tm_mday));
			break;
		case 0x43://Month BCD format
			this->sendD(this->D2BCD(((unsigned char)this->getDate()->tm_mon))+1);
			break;
		case 0x44://Year low BCD format
			this->sendD(this->D2BCD((unsigned char)this->getDate()->tm_year));
			break;
		case 0x45://Year high BCD format
			this->sendD(this->D2BCD((unsigned char)((this->getDate()->tm_year+1900)/100)));
			break;
		case 0x46 ... 0x4F:
		case 0x52 ... 0x5F:
			this->sendD(0x00);
			break;
		default:
			break;
	}
}