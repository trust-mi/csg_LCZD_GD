#ifndef _RELEASE_H_
#define _RELEASE_H_
uint16 get_Apdu_RELEASE_request_len(uint8 *pAPDU);
void rx_rq_Release(TRxAPDU *pRxApdu);
void tx_rq_Release_Notification(void);
#endif
