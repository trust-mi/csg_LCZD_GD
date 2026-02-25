#include <stdarg.h>
#include <string.h> 
#include "ctype.h"
#include "os.h"

/*---------------------------------------------------------------------*/
/* Symbol Definitions                                                  */
/*---------------------------------------------------------------------*/
#define NL					0x0A
#define CR					0x0D
#define BSP					0x08
#define CTRLZ				0x1A
#define RUBOUT				0x7F
#define DEFAULT				-1
#define DEFAULT_P			6		/* default precision */

/*---------------------------------------------------------------------*/
/* General Constants                                                   */
/*---------------------------------------------------------------------*/
#define DECIMAL_BUFF_SIZE   40
#define HEX_BUFF_SIZE       16

/*---------------------------------------------------------------------*/
/* This structure is used to store information obtained from parsing a */
/* format specifier.                                                   */
/*---------------------------------------------------------------------*/
typedef struct {
    int32 width;						/* field width */
    int32 precision;					/* precision specifier */
    uint32 count;					/* character count */
									/* BOOLEAN flags with default values */
    uint8 space;						/* FALSE */
    uint8 right;						/* TRUE */
    uint8 alter;						/* FALSE */
    uint8 plus;						/* FALSE */
    uint8 zero;						/* FALSE */
    uint8 mod;						/* process modifier */
    uint8 type;						/* conversion type */
} FORMAT;

/*---------------------------------------------------------------------*/
/* Buffer structure - used to set up the formatted output.             */
/*---------------------------------------------------------------------*/
typedef struct{
    uint8 *ptrFirst;					/* ptr to first pTKItion in buffer */
    uint8 *ptrCur;					/* ptr to current pTKItion in buffer */
} BUFFER;

static uint32 output(BUFFER *BuffInfo, char *format, va_list *arg_pt,uint32 bufSize);
static void  decout(BUFFER *BuffInfo, FORMAT *f_flags, va_list *arg_pt);
static void  hexout(BUFFER *BuffInfo, FORMAT *f_flags, va_list *arg_pt);
static void  stringout(BUFFER *BuffInfo,FORMAT *f_flags,va_list *arg_pt,uint32 bufSize);
static void  charout(BUFFER *BuffInfo,va_list *arg_pt);
static void  strout(BUFFER *BuffInfo, FORMAT *f_flags, uint8 *str, int32 len);
static char *percent(char *format, FORMAT *f_flags, va_list *arg_pt);

INT DF_sprintf2(char *buf, char *format, va_list *arg_pt)
{
INT count ;
BUFFER bufferInfo;
 
	if ((buf == NULL) || (format == NULL))
		return ( -1 );				/* Abort */
	bufferInfo.ptrCur = (uint8 *)buf;

	count=(INT)output(&bufferInfo, format, arg_pt,0xFFFF);
	*(bufferInfo.ptrCur) = '\0';    /* Add trailing NULL */
	return count;
}

INT DF_sprintf(char *buf, char *format, ...)
{
uint32   count;
va_list arg_pt;
BUFFER bufferInfo;
 
	if ( ( buf == NULL ) || ( format == NULL ) )
		return ( -1 );              /* Abort */
 
	/*---------------------------------------------------------------------*/
	/* will store string directly in the users buffer                      */
	/*---------------------------------------------------------------------*/
	bufferInfo.ptrCur = (uint8 *)buf; 
	va_start(arg_pt, format); 
	/*---------------------------------------------------------------------*/
	/* process the string                                                  */
	/*---------------------------------------------------------------------*/
	count = output(&bufferInfo, format, &arg_pt,0xffff);
	*(bufferInfo.ptrCur) = '\0';	/* Add trailing NULL */ 
	va_end(arg_pt);

	return (INT)(count); 
}

TStrGrp *strGrpCreat(void)
{
TStrGrp *p=MemAlloc(sizeof(TStrGrp));

	if(NULL != p)
	{
		p->pStr	= MemAlloc(4096);
		if(NULL != p->pStr)
		{
			p->dwBufSize	= 4096;
			p->length		= 0;
		}
		else
		{
			MemFree(p);
			p	= NULL;
		}
	}
	return p;
}

char *strGrpAdd(TStrGrp *pStrGrp, const char *source)
{
int strSize=(int)strlen(source);	
char *p=NULL;
uint32 dwSize;

	if(NULL != pStrGrp)
	{
		if((uint32)(pStrGrp->length+strSize) > pStrGrp->dwBufSize)
		{
			dwSize	= (uint32)(((pStrGrp->length+strSize+4095)/4096)*4096);
			p	= MemAlloc(dwSize);	
			if(NULL == p)
				return pStrGrp->pStr;
			memcpy(p,pStrGrp->pStr,(uint32)pStrGrp->length);
			pStrGrp->dwBufSize	= dwSize;
			MemFree(pStrGrp->pStr);
			pStrGrp->pStr	= p;
		}
		memcpy(&pStrGrp->pStr[pStrGrp->length],source,(uint32)strSize);
		pStrGrp->length	+= strSize;
		p	= pStrGrp->pStr;
	}
	return p;
}

void strGrpDestory(TStrGrp *pstrGrp)
{
	if(NULL != pstrGrp)
	{
		MemFree(pstrGrp->pStr);
		MemFree(pstrGrp);
	}
}

#if(MOS_MSVC)
int snprintf(char *buf, size_t size, const char *format, ...)
{
uint32   count;
va_list arg_pt;
BUFFER bufferInfo;
 
	if ( ( buf == NULL ) || ( format == NULL ) )
		return ( -1 );              /* Abort */
 
	/*---------------------------------------------------------------------*/
	/* will store string directly in the users buffer                      */
	/*---------------------------------------------------------------------*/
	bufferInfo.ptrCur = (uint8 *)buf; 
	va_start(arg_pt, format); 
	/*---------------------------------------------------------------------*/
	/* process the string                                                  */
	/*---------------------------------------------------------------------*/
	count = output(&bufferInfo, format, &arg_pt,size-1);
	buf[size-1]='\0';
	*(bufferInfo.ptrCur) = '\0';	/* Add trailing NULL */ 
	va_end(arg_pt);
	
	return(count); 
}
#endif

static uint32 output(BUFFER *BuffInfo, char *format, va_list *arg_pt,uint32 bufSize)
{
BOOL bBreak=FALSE;
FORMAT f_flags;
	
	f_flags.count = 0;
	if (format == NULL)
		format = (char *)"(null)";
	
	/*---------------------------------------------------------------------*/
	/* Process characters in 'format ' string until null terminator is     */
	/* reached.  If the character is not a '%' then simply print it.       */
	/* Otherwise it will require further processing.                       */
	/*---------------------------------------------------------------------*/
	while (*format != '\0')
	{
		if (*format != '%')
		{
			*(BuffInfo->ptrCur) =(uint8)(*format++);
			++(BuffInfo->ptrCur);
			
			f_flags.count++;
		}
		else
		{
			/*-------------------------------------------------------------*/
			/* Set up the fields in the format structure.                  */
			/*-------------------------------------------------------------*/
			format++;
			format = percent(format, &f_flags, arg_pt);
			
			switch (f_flags.type)
			{
			case 'd':
			case 'u'://此处大小是变化
				if((f_flags.count+10) <= bufSize)
				{					
					decout(BuffInfo, &f_flags, arg_pt);
				}
				else	bBreak	= TRUE;
				break;
			case 'x':
			case 'X':
				if((f_flags.count+8) <= bufSize)
				{					
					hexout(BuffInfo, &f_flags, arg_pt);
				}
				else
					bBreak	= TRUE;
				break;
			case 'c':
				charout(BuffInfo,arg_pt);
				f_flags.count++;
				break;
			case 's':
				stringout(BuffInfo,&f_flags,arg_pt,bufSize);
				break;
			case '%':
				*(BuffInfo->ptrCur) ='%';
				++(BuffInfo->ptrCur);
				
				f_flags.count++;
				break;
			default:
				break;
			}
		}
		if((f_flags.count >= bufSize)||bBreak)
			break;
	}
	return f_flags.count;
}

static void decout(BUFFER *BuffInfo, FORMAT *f_flags, va_list *arg_pt)
{//转换%d格式(支持%0nd...)
uint8 dec_buff[DECIMAL_BUFF_SIZE], *pt, neg;
int32 val_s, s_length;
uint32 val, val_u, t_count;

	t_count = 0;
	pt	= &dec_buff[DECIMAL_BUFF_SIZE-1];
	neg = FALSE;

	if (f_flags->mod == 'h')
    {
		val_u = (uint16) va_arg((*arg_pt), int32);
		val_s = (short) val_u;
    }
	else
    {
		val_u = (uint32) va_arg((*arg_pt), int32);
		val_s = (int32) val_u;
    }
	
	/*---------------------------------------------------------------------*/
	/* Null terminate the output string.  Not included in output count.    */
	/*---------------------------------------------------------------------*/
	*(pt--) = '\0';
	
	if ( f_flags->type == 'u' )       /* unsigned decimal */
    {
		val = val_u;
    }
	else                              /* signed decimal */
    {
		/*-----------------------------------------------------------------*/
		/* If val is negative, set the true flag and multiply by -1.       */
		/*-----------------------------------------------------------------*/
		if (val_s < 0)
        {
			neg = TRUE;
			val = (uint32)(-val_s);
        }
		else
			val = (uint32)val_s;
    }
	
	/*---------------------------------------------------------------------*/
	/* While val is greater than zero, output characters to the string     */
	/* from right to left.                                                 */
	/*---------------------------------------------------------------------*/
	do  {
		int32 tmp;
		tmp = (int32)val;
		tmp%=10;
		*(pt--) = (uint8) (tmp + '0');
		val/=10;
		t_count++;
    } while (val != 0);
	
	while (t_count < (uint32)f_flags->precision)
    {
		*(pt--) = '0';
		t_count++;
    }
	
	pt++;
	if (f_flags->zero)
    {
		s_length = (int32)strlen((const char *)pt);
		//wcp    while (f_flags->width > s_length + 1)
		while (f_flags->width > s_length )
        {
			*(--pt) = '0';
			s_length += 1;
        }
    }
	
	/*---------------------------------------------------------------------*/
	/* Add leading plus or minus sign, and/or leading zero if needed.      */
	/*---------------------------------------------------------------------*/
	if (neg)
		*(--pt) = '-';
	f_flags->precision = DEFAULT;
	
	strout(BuffInfo, f_flags, pt, (int32)strlen((const char *)pt));	
}

static void hexout(BUFFER *BuffInfo, FORMAT *f_flags, va_list *arg_pt)
{
uint8 c, *pt, d[HEX_BUFF_SIZE], hexbuff[HEX_BUFF_SIZE];
uint32 val, t_count;
int32 s_length;
uint16 i;
	
	t_count = 0;
	/*---------------------------------------------------------------------*/
	/* Set up the array of hex digits used in conversion.                  */
	/*---------------------------------------------------------------------*/
	for (i = 0; i <= 9; i++)
		d[i] = (uint8)('0' + i);
	c = (uint8)((f_flags->type == 'X') ? 'A' : 'a');
	for (i = 10; i <= 15; i++)
		d[i] = c++;
	
	/*---------------------------------------------------------------------*/
	/* Obtain the value to be output.                                      */
	/*---------------------------------------------------------------------*/
	if (f_flags->mod == 'h')
		val = (uint16) va_arg((*arg_pt), uint32);
	else
		val = (uint32) va_arg((*arg_pt), uint32);
	
	/*---------------------------------------------------------------------*/
	/* Null terminate string then process the value.                       */
	/*---------------------------------------------------------------------*/
	pt = &hexbuff[HEX_BUFF_SIZE-1];
	*(pt--) = '\0';
	
	/*---------------------------------------------------------------------*/
	/* Process the value                                                   */
	/*---------------------------------------------------------------------*/
	do
    {
		*(pt--) = d[val & 0xf];
		t_count++;
    } while (val >>= 4);
	
	while (t_count < (uint32)f_flags->precision)
    {
		*(pt--) = '0';
		t_count++;
    }
	
	/*---------------------------------------------------------------------*/
	/* Next check to see if the 0 flag was used in the format and if the   */
	/* current count is less than the specified field width.  If TRUE then */
	/* fill in the leading zeros.  Temporarily leave room in the field for */
	/* an optional plus or minus sign.                                     */
	/*---------------------------------------------------------------------*/
	pt++;
	
	if (f_flags->zero)
    {
		s_length = (int32)strlen((const char *)pt);
		if (f_flags->alter)
		{
			while (f_flags->width > s_length+2)
            {
				*(--pt) = '0';
				s_length += 1;
            }
		}
		else
		{
			while (f_flags->width > s_length)
			{
				*(--pt) = '0';
				s_length += 1;
			}
		}
    }
	/*---------------------------------------------------------------------*/
	/* If the "alternate form" flag is set, add 0x or 0X to the front of   */
	/* the string.                                                         */
	/*---------------------------------------------------------------------*/
	if (f_flags->alter)
    {
		if (f_flags->type == 'x')
			*(--pt) = 'x';
		else
			*(--pt) = 'X';
		*(--pt) = '0';
    }
	f_flags->precision = DEFAULT;
	strout(BuffInfo, f_flags, pt, (int32)strlen((const char *)pt));
}

static void charout(BUFFER *BuffInfo,va_list *arg_pt)
{
uint8 cbuf = (uint8) va_arg((*arg_pt), uint32);

	*(BuffInfo->ptrCur) =cbuf;
	++(BuffInfo->ptrCur);
}

static void stringout(BUFFER *BuffInfo,FORMAT *f_flags,va_list *arg_pt,uint32 dwBufSize)
{
uint8 *str;
	
	str = (uint8 *)va_arg((*arg_pt), char*);
	while(*str)	
	{
		*(BuffInfo->ptrCur) =*str++;
		++(BuffInfo->ptrCur);
		f_flags->count++;
		if(f_flags->count >= dwBufSize)
			break;
	}	
}

/***********************************************************************/
/*      strout: Output a formatted string, adding fill characters and  */
/*              field justification.                                   */
/*                                                                     */
/*      INPUTS: BuffInfo = ptr to BUFFER structure                     */
/*              f_flags = ptr to format data structure                 */
/*              str = ptr to string                                    */
/*              len = length of string                                 */
/*                                                                     */
/***********************************************************************/
static void strout(BUFFER *BuffInfo,FORMAT *f_flags, uint8 *str, int32 len)
{
int32 size;
uint32 i, count = 0;

	/*---------------------------------------------------------------------*/
	/* Check for a NULL string.                                            */
	/*---------------------------------------------------------------------*/
	if (len == 0)
		str = (uint8 *)"(null)";
	/*---------------------------------------------------------------------*/
	/* Calculate the field width.                                          */
	/*---------------------------------------------------------------------*/
	f_flags->count += (uint32)len;
	size = (f_flags->width < len ) ? len : f_flags->width;
	/*---------------------------------------------------------------------*/
	/* If the right justified field is set, fill the leading characters    */
	/* with blanks.                                                        */
	/*---------------------------------------------------------------------*/
	if (f_flags->right)
	{
		for (i = (uint32)(size - len); i > 0; i--)
		{
			*(BuffInfo->ptrCur) =' ';
			++(BuffInfo->ptrCur);
			count++;
		}
		size = len;
	}
	/*---------------------------------------------------------------------*/
	/* Output the string.                                                  */
	/*---------------------------------------------------------------------*/
	while (*str != '\0' && len > 0)
	{
		*(BuffInfo->ptrCur) =*str++;
		++(BuffInfo->ptrCur);
		len--;
		size--;
	}
	/*---------------------------------------------------------------------*/
	/* If left justified, it may be necessary to pad end of the string.    */
	/*---------------------------------------------------------------------*/
	for (i = (uint32)(size - len); i > 0; i--)
	{
		*(BuffInfo->ptrCur) =' ';
		++(BuffInfo->ptrCur);
		count++;
	}
	f_flags->count += count;
}

/***********************************************************************/
/*     percent: Interpret a conversion specification                   */
/*                                                                     */
/*      INPUTS: format = ptr to current pTKItion in format string      */
/*              arg_pt = ptr to next argument                          */
/*                                                                     */
/*     RETURNS: Ptr to next char in format string past this specifier. */
/*     OUTPUTS: *f_flags = filled in with format specification         */
/*                                                                     */
/***********************************************************************/
static char *percent(char *format, FORMAT *f_flags, va_list *arg_pt)
{
uint8 p_flag = FALSE;

	/*---------------------------------------------------------------------*/
	/*  Initialize the f_flag structure with the default values.           */
	/*---------------------------------------------------------------------*/
	f_flags->width = DEFAULT;
	f_flags->precision = DEFAULT_P;
	f_flags->right = TRUE;
	f_flags->plus = FALSE;
	f_flags->alter = FALSE;
	f_flags->zero = FALSE;
	f_flags->space = FALSE;
	f_flags->type = '\0';
	f_flags->mod = '\0';

	/*---------------------------------------------------------------------*/
	/* Process the flags that may exists between the '%' and the start of  */
	/* the width specification.  The following flags may exist:            */
	/*                                                                     */
	/*      '-'    to set left justified                                   */
	/*      '+'    result will always have sign (+ or -)                   */
	/*      space  for leading space                                       */
	/*      '#'    for alternate form                                      */
	/*      '0'    use leading zeros instead of spaces.                    */
	/*                                                                     */
	/* The sequence of these flags is important.                           */
	/*---------------------------------------------------------------------*/
	if (*format == '-')
	{
		f_flags->right = FALSE;
		format++;
	}

	if (*format == '+')
	{
		f_flags->plus = TRUE;
		format++;
	}

	if (*format == ' ')
	{
		if (f_flags->plus == FALSE)
			f_flags->space = TRUE;
		format++;
	}

	if (*format == '#')
	{
		f_flags->alter = TRUE;
		format++;
	}

	if (*format == '0')
	{
		if (f_flags->right)
			f_flags->zero = TRUE;
		format++;
	}
	
	/*---------------------------------------------------------------------*/
	/* Process the width specification of the format.  The width can be    */
	/* specified by the next value in the arg_pt list.  If the next        */
	/* character is '*' then get the width from arg_pt with a call to the  */
	/* va_arg() macro.                                                     */
	/*                                                                     */
	/* The width can also be specified as a value in the format.   In this */
	/* case the width is specified by a decimal number.                    */
	/*---------------------------------------------------------------------*/
	if (*format == '*')
    {
		f_flags->width = va_arg((*arg_pt), INT);
		if (f_flags->width < 0)
        {
			f_flags->right = FALSE;
			f_flags->width = -f_flags->width;
        }
		format++;
    }
	else
    {
		if (isdigit(*format))
			for (f_flags->width = 0; isdigit(*format); )
				f_flags->width = f_flags->width * 10 + *format++ - '0';
    }
	
	/*---------------------------------------------------------------------*/
	/* Process the precision field.  The same options that are allowed for */
	/* the width field are permitted here.                                 */
	/*---------------------------------------------------------------------*/
	if (*format == '.')
    {
		p_flag = TRUE;
		format++;
		if (*format == '*')
        {
			f_flags->precision = va_arg((*arg_pt), INT);
			format++;
        }
		else
        {
			f_flags->precision = 0;
			while (isdigit (*format))
				f_flags->precision = f_flags->precision * 10 + *format++ - '0';
        }
    }
	
	/*---------------------------------------------------------------------*/
	/*  Check for process modifier characters. {h, l, L}                   */
	/*---------------------------------------------------------------------*/
	if ((*format == 'h') || (*format == 'l') || (*format == 'L'))
		f_flags->mod = (uint8)(*format++);
	
	/*---------------------------------------------------------------------*/
	/* Based on the type of conversion it may be necessary to readjust the */
	/* precision flag to a default value of 0.                             */
	/*---------------------------------------------------------------------*/
	if ((p_flag == FALSE) && (*format != 'c') && (*format != '%'))
		f_flags->precision = 0;
	
	/*---------------------------------------------------------------------*/
	/* The final step is to read in the conversion type.                   */
	/*---------------------------------------------------------------------*/
	f_flags->type = (uint8)(*format++);
	return format;
}
