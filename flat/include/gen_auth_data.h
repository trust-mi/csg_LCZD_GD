#ifndef _GET_AUTH_DATA_H_
#define _GET_AUTH_DATA_H_

#ifdef __cplusplus
extern "C" {
#endif


int sdt_msg_auth(unsigned char *data_in, unsigned int data_len, \
                 unsigned char *appid_in, unsigned int appid_len, \
                 unsigned char *ac_in, unsigned int ac_len, \
                 unsigned char *auth_data, unsigned int *auth_data_len,\
                 unsigned char *time_out);




#ifdef __cplusplus
}
#endif
#endif