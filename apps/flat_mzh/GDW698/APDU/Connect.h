#ifndef _CONNECT_H_
#define _CONNECT_H_

uint32 get_Apdu_CONNECT_request_len(uint8 *pAPDU);
void rx_rq_Connect(TRxAPDU *pRxApdu);
#endif
