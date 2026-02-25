#ifndef _V_LINUX_TYPES_H_
#define _V_LINUX_TYPES_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
	
typedef int pid_t;
typedef int rlim_t;
typedef int mode_t;
typedef DWORD uint32_t;
typedef	WORD uint16_t;

/* we return -1 and set errno on failure */
#define SCHED_FIFO  1
#define SCHED_RR    2
#define SCHED_OTHER 3
/* Scheduling Parameters, P1003.1b-1993, p. 249
   NOTE:  Fields whose name begins with "ss_" added by P1003.4b/D8, p. 33.  */

struct sched_param {
  int sched_priority;           /* Process execution scheduling priority */
};


#define	_CLOCK_T_	unsigned long		/* clock() */
#define	_TIME_T_	long			/* time() */
#define _CLOCKID_T_ 	unsigned long
#define _TIMER_T_   	unsigned long

typedef struct __pthread_t {char __dummy;} *pthread_t;
typedef struct __pthread_mutex_t {char __dummy;} *pthread_mutex_t;

typedef struct __pthread_key_t {char __dummy;} *pthread_key_t;
typedef struct __pthread_attr_t {char __dummy;} *pthread_attr_t;
typedef struct __pthread_mutexattr_t {char __dummy;} *pthread_mutexattr_t;
typedef struct __pthread_condattr_t {char __dummy;} *pthread_condattr_t;
typedef struct __pthread_cond_t {char __dummy;} *pthread_cond_t;

  /* These variables are not user alterable. This means you!. */
typedef struct
{
  pthread_mutex_t mutex;
  int state;
}
pthread_once_t;
typedef struct __pthread_rwlock_t {char __dummy;} *pthread_rwlock_t;
typedef struct __pthread_rwlockattr_t {char __dummy;} *pthread_rwlockattr_t;

#define PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP (pthread_mutex_t)20
#define PTHREAD_MUTEX_INITIALIZER PTHREAD_ERRORCHECK_MUTEX_INITIALIZER_NP
#define PTHREAD_ONCE_INIT { PTHREAD_MUTEX_INITIALIZER, 0 }

typedef _TIME_T_ time_t;
/* Time Value Specification Structures, P1003.1b-1993, p. 261 */
struct timespec {
  time_t  tv_sec;   /* Seconds */
  long    tv_nsec;  /* Nanoseconds */
};
struct itimerspec {
  struct timespec  it_interval;  /* Timer period */
  struct timespec  it_value;     /* Timer expiration */
};

//函数原型及函数指针定义声明
//typedef int (*F_pthread_cond_broadcast) (pthread_cond_t *);
//typedef int (*F_pthread_cond_destroy) (pthread_cond_t *);
//typedef int (*F_pthread_cond_init) (pthread_cond_t *, const pthread_condattr_t *);
//typedef int (*F_pthread_cond_signal) (pthread_cond_t *);
//typedef int (*F_pthread_cond_timedwait) (pthread_cond_t *,
//			    pthread_mutex_t *, const struct timespec *);
//typedef int (*F_pthread_cond_wait) (pthread_cond_t *, pthread_mutex_t *);
//typedef int (*F_pthread_condattr_destroy) (pthread_condattr_t *);
//typedef int (*F_pthread_condattr_getpshared) (const pthread_condattr_t *, int *);
//typedef int (*F_pthread_condattr_init) (pthread_condattr_t *);
//typedef int (*F_pthread_condattr_setpshared) (pthread_condattr_t *, int);

typedef unsigned (*F_sleep)(unsigned int);
typedef int (*F_nanosleep) (const struct timespec  *, struct timespec *);
typedef int (*F_usleep) (unsigned long __useconds);
typedef int (*F_pthread_create) (pthread_t *, const pthread_attr_t *,
		    void *(*)(void *), void *);
typedef int (*F_pthread_attr_getstackaddr)(const pthread_attr_t *, void ** );
typedef int (*F_pthread_attr_setstackaddr)(const pthread_attr_t *, void *);
typedef int (*F_pthread_attr_getstacksize)(const pthread_attr_t *, size_t *);
typedef int (*F_pthread_attr_setstacksize)(const pthread_attr_t *, size_t);
//typedef int (*F_pthread_detach) (pthread_t);
//typedef int (*F_pthread_equal) (pthread_t, pthread_t);
//typedef void (*F_pthread_exit) (void *);
//typedef int (*F_pthread_getschedparam) (pthread_t, int *, struct sched_param *);
//typedef void* (*F_pthread_getspecific) (pthread_key_t);
typedef int (*F_pthread_join) (pthread_t, void **);
typedef int (*F_pthread_exit) (void *);
//typedef int (*F_pthread_key_create) (pthread_key_t *, void (*)(void *));
//typedef int (*F_pthread_key_delete) (pthread_key_t);
typedef pthread_t (*F_pthread_self) (void);

typedef void* (*F_pthread_getspecific) (pthread_key_t);
typedef int (*F_pthread_setspecific) (pthread_key_t, const void *);
typedef int (*F_pthread_key_create) (pthread_key_t *, void (*)(void *));
typedef int (*F_pthread_key_delete) (pthread_key_t);
typedef int (*F_pthread_once) (pthread_once_t *, void (*)(void));

/* Mutex's */
typedef int (*F_pthread_mutex_destroy) (pthread_mutex_t *);
typedef int (*F_pthread_mutex_getprioceiling) (const pthread_mutex_t *, int *);
typedef int (*F_pthread_mutex_init) (pthread_mutex_t *, const pthread_mutexattr_t *);
typedef int (*F_pthread_mutex_lock) (pthread_mutex_t *);
typedef int (*F_pthread_mutex_setprioceiling) (pthread_mutex_t *, int, int *);
typedef int (*F_pthread_mutex_trylock) (pthread_mutex_t *);
typedef int (*F_pthread_mutex_unlock) (pthread_mutex_t *);
typedef int (*F_pthread_mutexattr_destroy) (pthread_mutexattr_t *);
typedef int (*F_pthread_mutexattr_init) (pthread_mutexattr_t *);
/* Attributes */
typedef int (*F_pthread_attr_destroy) (pthread_attr_t *);
typedef int (*F_pthread_attr_getdetachstate) (const pthread_attr_t *, int *);
typedef int (*F_pthread_attr_setdetachstate) (pthread_attr_t *, int);
typedef int (*F_pthread_attr_getinheritsched) (const pthread_attr_t *, int *);
typedef int (*F_pthread_attr_setinheritsched) (pthread_attr_t *, int);
typedef int (*F_pthread_attr_getschedparam) (const pthread_attr_t *, struct sched_param *);
typedef int (*F_pthread_attr_setschedparam) (pthread_attr_t *,  struct sched_param *);
typedef int (*F_pthread_attr_getschedpolicy) (const pthread_attr_t *, int *);
typedef int (*F_pthread_attr_setschedpolicy) (pthread_attr_t *, int);
typedef int (*F_pthread_attr_getscope) (const pthread_attr_t *, int *);
typedef int (*F_pthread_attr_init) (pthread_attr_t *);
typedef int (*F_pthread_attr_setscope) (pthread_attr_t *, int);

/* max priority for policy */
typedef int (*F_sched_get_priority_max) (int);
/* min priority for policy */
typedef int (*F_sched_get_priority_min) (int);
/* get sched params for process */
typedef int (*F_sched_getparam) (pid_t, struct sched_param *);
/* get the scheduler for pid */
typedef int (*F_sched_getscheduler) (pid_t);
/* get the time quantum for pid */
typedef int (*F_sched_rr_get_interval) (pid_t, struct timespec *);
/* set the scheduling parameters */
typedef int (*F_sched_setparam) (pid_t, struct sched_param *);
/* set the scheduler */
typedef int (*F_sched_setscheduler) (pid_t, int, const struct sched_param *);
/* yield the cpu */
typedef int (*F_sched_yield) (void);

/* Semaphores */
#ifndef __INSIDE_CYGWIN__
  typedef struct __sem_t {char __dummy;} *sem_t;
#endif

#define SEM_FAILED 0
#define SEM_VALUE_MAX 1147483648

typedef int (*F_sem_init) (sem_t * sem, int pshared, unsigned int value);
typedef int (*F_sem_destroy) (sem_t * sem);
typedef sem_t* (*F_sem_open) (const char *name, int oflag, ...);
typedef int (*F_sem_close) (sem_t *sem);
typedef int (*F_sem_wait) (sem_t * sem);
typedef int (*F_sem_trywait) (sem_t * sem);
typedef int (*F_sem_timedwait) (sem_t * sem, const struct timespec *abstime);
typedef int (*F_sem_post) (sem_t * sem);
typedef int (*F_sem_getvalue) (sem_t * sem, int *sval);

#define	_FOPEN		(-1)	/* from sys/file.h, kernel use only */
#define	_FREAD		0x0001	/* read enabled */
#define	_FWRITE		0x0002	/* write enabled */
#define	_FAPPEND	0x0008	/* append (writes guaranteed at the end) */
#define	_FMARK		0x0010	/* internal; mark during gc() */
#define	_FDEFER		0x0020	/* internal; defer for next gc pass */
#define	_FASYNC		0x0040	/* signal pgrp when data ready */
#define	_FSHLOCK	0x0080	/* BSD flock() shared lock present */
#define	_FEXLOCK	0x0100	/* BSD flock() exclusive lock present */
#define	_FCREAT		0x0200	/* open with file create */
#define	_FTRUNC		0x0400	/* open with truncation */
#define	_FEXCL		0x0800	/* error on open if file exists */
#define	_FNBIO		0x1000	/* non blocking I/O (sys5 style) */
#define	_FSYNC		0x2000	/* do all writes synchronously */
#define	_FNONBLOCK	0x4000	/* non blocking I/O (POSIX style) */
#define	_FNDELAY	_FNONBLOCK	/* non blocking I/O (4.2 style) */
#define	_FNOCTTY	0x8000	/* don't assign a ctty on this open */

#define	O_ACCMODE	(O_RDONLY|O_WRONLY|O_RDWR)

/*
 * Flag values for open(2) and fcntl(2)
 * The kernel adds 1 to the open modes to turn it into some
 * combination of FREAD and FWRITE.
 */
#define	O_RDONLY	0		/* +1 == FREAD */
#define	O_WRONLY	1		/* +1 == FWRITE */
#define	O_RDWR		2		/* +1 == FREAD|FWRITE */
#define	O_APPEND	_FAPPEND
#define	O_CREAT		_FCREAT
#define	O_TRUNC		_FTRUNC
#define	O_EXCL		_FEXCL
#define O_SYNC		_FSYNC
#define O_NDELAY	_FNDELAY 	/*set in include/fcntl.h */
/*	O_NDELAY	_FNBIO 		set in include/fcntl.h */
#define	O_NONBLOCK	_FNONBLOCK
#define	O_NOCTTY	_FNOCTTY
/* For machines which care - */
#if defined (_WIN32) || defined (__CYGWIN__)
#define _FBINARY        0x10000
#define _FTEXT          0x20000
#define _FNOINHERIT	0x40000

#define O_BINARY	_FBINARY
#define O_TEXT		_FTEXT
#define O_NOINHERIT	_FNOINHERIT

/* The windows header files define versions with a leading underscore.  */
#define _O_RDONLY	O_RDONLY
#define _O_WRONLY	O_WRONLY
#define _O_RDWR		O_RDWR
#define _O_APPEND	O_APPEND
#define _O_CREAT	O_CREAT
#define _O_TRUNC	O_TRUNC
#define _O_EXCL		O_EXCL
#define _O_TEXT		O_TEXT
#define _O_BINARY	O_BINARY
#define _O_RAW		O_BINARY
#define _O_NOINHERIT	O_NOINHERIT
#endif

#ifndef	_POSIX_SOURCE

/*
 * Flags that work for fcntl(fd, F_SETFL, FXXXX)
 */
#define	FAPPEND		_FAPPEND
#define	FSYNC		_FSYNC
#define	FASYNC		_FASYNC
#define	FNBIO		_FNBIO
#define	FNONBIO		_FNONBLOCK	/* XXX fix to be NONBLOCK everywhere */
#define	FNDELAY		_FNDELAY

/*
 * Flags that are disallowed for fcntl's (FCNTLCANT);
 * used for opens, internal state, or locking.
 */
#define	FREAD		_FREAD
#define	FWRITE		_FWRITE
#define	FMARK		_FMARK
#define	FDEFER		_FDEFER
#define	FSHLOCK		_FSHLOCK
#define	FEXLOCK		_FEXLOCK

/*
 * The rest of the flags, used only for opens
 */
#define	FOPEN		_FOPEN
#define	FCREAT		_FCREAT
#define	FTRUNC		_FTRUNC
#define	FEXCL		_FEXCL
#define	FNOCTTY		_FNOCTTY

#endif	/* !_POSIX_SOURCE */

/* XXX close on exec request; must match UF_EXCLOSE in user.h */
#define	FD_CLOEXEC	1	/* posix */

/* fcntl(2) requests */
#define	F_DUPFD		0	/* Duplicate fildes */
#define	F_GETFD		1	/* Get fildes flags (close on exec) */
#define	F_SETFD		2	/* Set fildes flags (close on exec) */
#define	F_GETFL		3	/* Get file flags */
#define	F_SETFL		4	/* Set file flags */
#ifndef	_POSIX_SOURCE
#define	F_GETOWN 	5	/* Get owner - for ASYNC */
#define	F_SETOWN 	6	/* Set owner - for ASYNC */
#endif	/* !_POSIX_SOURCE */
#define	F_GETLK  	7	/* Get record-locking information */
#define	F_SETLK  	8	/* Set or Clear a record-lock (Non-Blocking) */
#define	F_SETLKW 	9	/* Set or Clear a record-lock (Blocking) */
#ifndef	_POSIX_SOURCE
#define	F_RGETLK 	10	/* Test a remote lock to see if it is blocked */
#define	F_RSETLK 	11	/* Set or unlock a remote lock */
#define	F_CNVT 		12	/* Convert a fhandle to an open fd */
#define	F_RSETLKW 	13	/* Set or Clear remote record-lock(Blocking) */
#endif	/* !_POSIX_SOURCE */

/* fcntl(2) flags (l_type field of flock structure) */
#define	F_RDLCK		1	/* read lock */
#define	F_WRLCK		2	/* write lock */
#define	F_UNLCK		3	/* remove lock(s) */
#define SEEK_CUR    1
#define SEEK_END    2
#define SEEK_SET    0

typedef long		off_t;

typedef	unsigned short	uid_t;
typedef	unsigned short	gid_t;

struct flock {
	short	 l_type;	/* F_RDLCK, F_WRLCK, or F_UNLCK */
	short	 l_whence;	/* flag to choose starting offset */
	off_t	 l_start;	/* relative offset, in bytes */
	off_t	 l_len;		/* length, in bytes; 0 means lock to EOF */
	short	 l_pid;		/* returned with F_GETLK */
	short	 l_xxx;		/* reserved for future use */
};
#ifndef _FILE_DEFINED
struct _iobuf {
        char *_ptr;
        int   _cnt;
        char *_base;
        int   _flag;
        int   _file;
        int   _charbuf;
        int   _bufsiz;
        char *_tmpfname;
        };
typedef struct _iobuf FILE;
#define _FILE_DEFINED
#endif

typedef int (*F_open) (const char *, int, ...);
typedef int (*F_close) (int);
typedef long (*F_lseek) (int, long, int);
typedef int (*F_read) (int, void *, unsigned int);
typedef int (*F_write) (int, const void *, unsigned int);
typedef int (*F_creat) (const char *, int);
typedef int (*F_pread)(int __fd, void *__buf, size_t __nbytes, off_t __offset);
typedef int (*F_pwrite)(int __fd, const void *__buf, size_t __nbytes, off_t __offset);
typedef int (*F_eof) (int);
typedef int (*F_filelength) (int);
typedef int (*F_fcntl) (int, int, ...);
typedef int (*F_remove) (const char *);
typedef int (*F_mkdir) (const char *_path, mode_t __mode );
typedef int (*F_rmdir) (const char *_path);
typedef int (*F_ioctl) (int __fd, int __cmd, ...);

//int __cdecl isatty(int);
//int __cdecl locking(int, int, long);
//char * __cdecl mktemp(char *);
//int __cdecl setmode(int, int);
//int __cdecl sopen(const char *, int, int, ...);
//long __cdecl tell(int);
//int __cdecl umask(int);
//int __cdecl unlink(const char *);

//stat
#ifndef __timestruc_t_defined
#define __timestruc_t_defined
typedef struct timespec timestruc_t;
#endif /*__timestruc_t_defined*/
#ifndef __blksize_t_defined
#define __blksize_t_defined
typedef long blksize_t;
#endif /*__blksize_t_defined*/
#ifndef __blkcnt_t_defined
#define __blkcnt_t_defined
typedef long __blkcnt32_t;
//typedef long long __blkcnt64_t;
typedef __int64 __blkcnt64_t;//wfg
#ifdef __CYGWIN_USE_BIG_TYPES__
typedef __blkcnt64_t  blkcnt_t;
#else
typedef __blkcnt32_t  blkcnt_t;
#endif
#endif /*__blkcnt_t_defined*/
//#ifdef __CYGWIN__
#define __CYGWIN__
//#define __CYGWIN_USE_BIG_TYPES__

#ifndef __dev_t_defined
#define __dev_t_defined
typedef short __dev16_t;
typedef unsigned long __dev32_t;
#ifdef __CYGWIN_USE_BIG_TYPES__
typedef __dev32_t dev_t;
#else
typedef __dev16_t dev_t;
#endif
#endif /*__dev_t_defined*/

#ifndef __ino_t_defined
#define __ino_t_defined
typedef unsigned long __ino32_t;
//typedef unsigned long long __ino64_t;
typedef unsigned __int64 __ino64_t;//wfg

#ifdef __CYGWIN_USE_BIG_TYPES__
typedef __ino64_t ino_t;
#else
typedef __ino32_t ino_t;
#endif
#endif /*__ino_t_defined*/
typedef unsigned short nlink_t;

/*
struct tm
{
  int	tm_sec;
  int	tm_min;
  int	tm_hour;
  int	tm_mday;
  int	tm_mon;
  int	tm_year;
  int	tm_wday;
  int	tm_yday;
  int	tm_isdst;
};
*/

struct	stat 
{
  dev_t		st_dev;
  ino_t		st_ino;
  mode_t	st_mode;
  nlink_t	st_nlink;
  uid_t		st_uid;
  gid_t		st_gid;
  dev_t		st_rdev;
  off_t		st_size;
  /* SysV/sco doesn't have the rest... But Solaris, eabi does.  */
#if defined(__svr4__) && !defined(__PPC__) && !defined(__sun__)
  time_t	st_atime;
  time_t	st_mtime;
  time_t	st_ctime;
#else
  time_t	st_atime;
  long		st_spare1;
  time_t	st_mtime;
  long		st_spare2;
  time_t	st_ctime;
  long		st_spare3;
  long		st_blksize;
  long		st_blocks;
  long	st_spare4[2];
#endif
};
/*
struct stat
{
  dev_t         st_dev;
  ino_t         st_ino;
  mode_t        st_mode;
  nlink_t       st_nlink;
  uid_t         st_uid;
  gid_t         st_gid;
  dev_t         st_rdev;
  off_t         st_size;
  timestruc_t   st_atim;
  timestruc_t   st_mtim;
  timestruc_t   st_ctim;
  blksize_t     st_blksize;
  blkcnt_t      st_blocks;
  long          st_spare4[2];
};
*/

#define		_IFMT	0170000	/* type of file */
#define		_IFDIR	0040000	/* directory */
#define		_IFCHR	0020000	/* character special */
#define		_IFBLK	0060000	/* block special */
#define		_IFREG	0100000	/* regular */
#define		_IFLNK	0120000	/* symbolic link */
#define		_IFSOCK	0140000	/* socket */
#define		_IFIFO	0010000	/* fifo */

#define	S_ISBLK(m)	(((m)&_IFMT) == _IFBLK)
#define	S_ISCHR(m)	(((m)&_IFMT) == _IFCHR)
#define	S_ISDIR(m)	(((m)&_IFMT) == _IFDIR)
#define	S_ISFIFO(m)	(((m)&_IFMT) == _IFIFO)
#define	S_ISREG(m)	(((m)&_IFMT) == _IFREG)
#define	S_ISLNK(m)	(((m)&_IFMT) == _IFLNK)
#define	S_ISSOCK(m)	(((m)&_IFMT) == _IFSOCK)

typedef int (*F_stat)( const char *__path, struct stat *__sbuf );
typedef struct tm *(*F_localtime) (const time_t *_timer);

/* Non posix calls */
typedef int (*F_pthread_suspend) (pthread_t);
typedef int (*F_pthread_continue) (pthread_t);

//termio
#define	TIOCMGET	0x5415
#define	TIOCMBIS	0x5416
#define	TIOCMBIC	0x5417
#define	TIOCMSET	0x5418
#define	TIOCINQ		0x541B

/* TIOCINQ is utilized instead of FIONREAD which has been
accupied for other purposes under CYGWIN.
Other UNIX ioctl requests has been omited because
effects of their work one can achive by standard
POSIX commands */

#define TIOCSBRK	0x5427
#define TIOCCBRK	0x5428

#define	TIOCM_DTR	0x002
#define	TIOCM_RTS	0x004
#define	TIOCM_CTS	0x020
#define	TIOCM_CAR	0x040
#define	TIOCM_RNG	0x080
#define	TIOCM_DSR	0x100
#define	TIOCM_CD	TIOCM_CAR
#define	TIOCM_RI	TIOCM_RNG

#define TCOOFF		0
#define TCOON		1
#define TCIOFF		2
#define TCION		3

#define TCGETA	5
#define TCSETA	6
#define TCSETAW		7
#define TCSETAF		8

#define TCIFLUSH	0
#define TCOFLUSH	1
#define TCIOFLUSH	2
#define TCFLSH          3

#define TCSAFLUSH	1
#define TCSANOW		2
#define TCSADRAIN	3
#define TCSADFLUSH	4

#define TIOCPKT		6

#define TIOCPKT_DATA		 0
#define TIOCPKT_FLUSHREAD	 1
#define TIOCPKT_FLUSHWRITE	 2
#define TIOCPKT_STOP		 4
#define TIOCPKT_START		 8
#define TIOCPKT_NOSTOP		16
#define TIOCPKT_DOSTOP		32

//#define FIONBIO 0x8004667e /* To be compatible with socket version */

#define CTRL(ch)	((ch)&0x1F)

#define CNUL	0
#define CDEL	0x0007f
#define CESC	'\\'
#define CINTR	CTRL('C')
#define CQUIT	0x0001c
#define CERASE	CTRL('H')
#define CKILL	CTRL('U')
#define CEOT	CTRL('D')
#define CEOL	0
#define CEOL2	0
#define CEOF	CTRL('D')
#define CSTART	CTRL('Q')
#define CSTOP	CTRL('S')
#define CSWTCH	0x0001a
#define NSWTCH	0
#define CSUSP	CTRL('Z')
#define CDSUSP	CTRL('Y')
#define CRPRNT	CTRL('R')
#define CFLUSH	CTRL('O')
#define CWERASE	CTRL('W')
#define CLNEXT	CTRL('V')

/* iflag bits */
#define IGNBRK	0x00001
#define BRKINT	0x00002
#define IGNPAR	0x00004
#define IMAXBEL	0x00008
#define INPCK	0x00010
#define ISTRIP	0x00020
#define INLCR	0x00040
#define IGNCR	0x00080
#define ICRNL	0x00100
#define IXON	0x00400
#define IXOFF	0x01000
#define IUCLC	0x04000
#define IXANY	0x08000
#define PARMRK	0x10000

/* oflag bits */

#define OPOST	0x00001
#define OLCUC	0x00002
#define OCRNL	0x00004
#define ONLCR	0x00008
#define ONOCR	0x00010
#define ONLRET	0x00020
#define OFILL	0x00040
#define CRDLY	0x00180
#define CR0	0x00000
#define CR1	0x00080
#define CR2	0x00100
#define CR3	0x00180
#define NLDLY	0x00200
#define NL0	0x00000
#define NL1	0x00200
#define BSDLY	0x00400
#define BS0	0x00000
#define BS1	0x00400
#define TABDLY	0x01800
#define TAB0	0x00000
#define TAB1	0x00800
#define TAB2	0x01000
#define TAB3	0x01800
#define XTABS	0x01800
#define VTDLY	0x02000
#define VT0	0x00000
#define VT1	0x02000
#define FFDLY	0x04000
#define FF0	0x00000
#define FF1	0x04000
#define OFDEL	0x08000

/* cflag bits */

/* Baud rate values.  These must fit in speed_t, which is unsigned
   char.  See also the extended baud rates below.  These baud rates
   set an additional bit. */
#define CBAUD	 0x0100f
#define B0	 0x00000
#define B50	 0x00001
#define B75	 0x00002
#define B110	 0x00003
#define B134	 0x00004
#define B150	 0x00005
#define B200	 0x00006
#define B300	 0x00007
#define B600	 0x00008
#define B1200	 0x00009
#define B1800	 0x0000a
#define B2400	 0x0000b
#define B4800	 0x0000c
#define B9600	 0x0000d
#define B19200	 0x0000e
#define B38400	 0x0000f

#define CSIZE	 0x00030
#define CS5	 0x00000
#define CS6	 0x00010
#define CS7	 0x00020
#define CS8	 0x00030
#define CSTOPB	 0x00040
#define CREAD	 0x00080
#define PARENB	 0x00100
#define PARODD	 0x00200
#define HUPCL	 0x00400
#define CLOCAL	 0x00800

/* Extended baud rates above 37K. */
#define CBAUDEX	 0x0100f
#define B57600	 0x01001
#define B115200	 0x01002
#define B128000	 0x01003
#define B230400  0x01004
#define B256000	 0x01005
#define B460800  0x01006
#define B500000  0x01007
#define B576000  0x01008
#define B921600  0x01009
#define B1000000 0x0100a
#define B1152000 0x0100b
#define B1500000 0x0100c
#define B2000000 0x0100d
#define B2500000 0x0100e
#define B3000000 0x0100f

#define CRTSXOFF 0x04000
#define CRTSCTS	 0x08000

/* lflag bits */
#define ISIG	0x0001
#define ICANON	0x0002
#define ECHO	0x0004
#define ECHOE	0x0008
#define ECHOK	0x0010
#define ECHONL	0x0020
#define NOFLSH	0x0040
#define TOSTOP	0x0080
#define IEXTEN	0x0100
#define FLUSHO	0x0200
#define ECHOKE	0x0400
#define ECHOCTL	0x0800

#define VDISCARD	1
#define VEOL		2
#define VEOL2		3
#define VEOF		4
#define VERASE		5
#define VINTR		6
#define VKILL		7
#define VLNEXT		8
#define VMIN		9
#define VQUIT		10
#define VREPRINT	11
#define VSTART		12
#define VSTOP		13
#define VSUSP		14
#define VSWTC		15
#define VTIME		16
#define VWERASE	17

#define NCCS		18

/* `c_cc' member of 'struct termios' structure can be disabled by
   using the value _POSIX_VDISABLE.  */
#define	_POSIX_VDISABLE	'\0'

/* Compare a character C to a value VAL from the `c_cc' array in a
   `struct termios'.  If VAL is _POSIX_VDISABLE, no character can match it.  */
#define CCEQ(val, c)	((c) == (val) && (val) != _POSIX_VDISABLE)

typedef unsigned char cc_t;
typedef unsigned int  tcflag_t;
typedef unsigned int  speed_t;
typedef unsigned short otcflag_t;
typedef unsigned char ospeed_t;

struct __oldtermios
{
  otcflag_t	c_iflag;
  otcflag_t	c_oflag;
  otcflag_t	c_cflag;
  otcflag_t	c_lflag;
  char		c_line;
  cc_t		c_cc[NCCS];
  ospeed_t	c_ispeed;
  ospeed_t	c_ospeed;
};

struct termios
{
  tcflag_t	c_iflag;
  tcflag_t	c_oflag;
  tcflag_t	c_cflag;
  tcflag_t	c_lflag;
  char		c_line;
  cc_t		c_cc[NCCS];
  speed_t	c_ispeed;
  speed_t	c_ospeed;
};
typedef int (*F_tcgetattr) (int fd, struct termios *);
typedef int (*F_tcsetattr) (int fd, int, const struct termios *);
typedef int (*F_tcsendbreak) (int, int);
typedef int (*F_tcdrain) (int);
typedef int (*F_tcflush) (int, int);
typedef int (*F_tcflow) (int, int);
typedef int (*F_cfsetispeed) (struct termios *, speed_t);
typedef int (*F_cfsetospeed) (struct termios *, speed_t);
typedef int (*F_cfmakeraw) (struct termios *);

#define termio termios
#define cfgetospeed(tp)		((tp)->c_ospeed)
#define cfgetispeed(tp)		((tp)->c_ispeed)

//socket
// Socket types. 
#define SOCK_STREAM	1		// stream (connection) socket	
#define SOCK_DGRAM	2		// datagram (conn.less) socket	
#define SOCK_RAW	3		// raw socket			
#define SOCK_RDM	4		// reliably-delivered message	
#define SOCK_SEQPACKET	5		// sequential packet socket	

// Supported address families. 
//
// Address families.
 
#define AF_UNSPEC       0               // unspecified 
#define AF_UNIX         1               // local to host (pipes, portals) 
#define AF_LOCAL        1               // POSIX name for AF_UNIX 
#define AF_INET         2               // internetwork: UDP, TCP, etc. 
#define AF_IMPLINK      3               // arpanet imp addresses 
#define AF_PUP          4               // pup protocols: e.g. BSP 
#define AF_CHAOS        5               // mit CHAOS protocols 
#define AF_NS           6               // XEROX NS protocols 
#define AF_ISO          7               // ISO protocols 
#define AF_OSI          AF_ISO          // OSI is ISO 
#define AF_ECMA         8               // european computer manufacturers 
#define AF_DATAKIT      9               // datakit protocols 
#define AF_CCITT        10              // CCITT protocols, X.25 etc 
#define AF_SNA          11              // IBM SNA 
#define AF_DECnet       12              // DECnet 
#define AF_DLI          13              // Direct data link interface 
#define AF_LAT          14              // LAT 
#define AF_HYLINK       15              // NSC Hyperchannel 
#define AF_APPLETALK    16              // AppleTalk 
#define AF_NETBIOS      17              // NetBios-style addresses 
#if 0					// Not yet 
#define AF_INET6        23              // IP version 6 
#endif

#define AF_MAX          32
//
// Protocol families, same as address families for now.
 
#define PF_UNSPEC       AF_UNSPEC
#define PF_UNIX         AF_UNIX
#define PF_LOCAL        AF_LOCAL
#define PF_INET         AF_INET
#define PF_IMPLINK      AF_IMPLINK
#define PF_PUP          AF_PUP
#define PF_CHAOS        AF_CHAOS
#define PF_NS           AF_NS
#define PF_ISO          AF_ISO
#define PF_OSI          AF_OSI
#define PF_ECMA         AF_ECMA
#define PF_DATAKIT      AF_DATAKIT
#define PF_CCITT        AF_CCITT
#define PF_SNA          AF_SNA
#define PF_DECnet       AF_DECnet
#define PF_DLI          AF_DLI
#define PF_LAT          AF_LAT
#define PF_HYLINK       AF_HYLINK
#define PF_APPLETALK    AF_APPLETALK
#define PF_NETBIOS      AF_NETBIOS
#if 0
#define PF_INET6        AF_INET6
#endif

#define PF_MAX          AF_MAX

// Maximum queue length specificable by listen.  
#define SOMAXCONN       0x7fffffff

// Flags we can use with send/ and recv. 
#define MSG_OOB         0x1             // process out-of-band data 
#define MSG_PEEK        0x2             // peek at incoming message 
#define MSG_DONTROUTE   0x4             // send without using routing tables 
#define MSG_WINMASK     0x7             // flags understood by WinSock calls 
#define MSG_NOSIGNAL    0x20            // Don't raise SIGPIPE 
#define MSG_TRUNC       0x0100          // Normal data truncated 
#define MSG_CTRUNC      0x0200          // Control data truncated 

// Setsockoptions(2) level. Thanks to BSD these must match IPPROTO_xxx 
#define SOL_IP		0
#define SOL_IPX		256
#define SOL_AX25	257
#define SOL_ATALK	258
#define	SOL_NETROM	259
#define SOL_TCP		6
#define SOL_UDP		17

// IP options 
#ifndef IPTOS_LOWDELAY
#define	IPTOS_LOWDELAY		0x10
#define	IPTOS_THROUGHPUT	0x08
#define	IPTOS_RELIABILITY	0x04
#endif

// These need to appear somewhere around here 
#define IP_DEFAULT_MULTICAST_TTL        1
#define IP_DEFAULT_MULTICAST_LOOP       1
#define IP_MAX_MEMBERSHIPS              20

// IP options for use with getsockopt/setsockopt 
#define IP_OPTIONS			 1
#define IP_HDRINCL			 2
#define IP_TOS				 3
#define IP_TTL				 4
#define IP_MULTICAST_IF			 9
#define IP_MULTICAST_TTL		10
#define IP_MULTICAST_LOOP		11
#define IP_ADD_MEMBERSHIP		12
#define IP_DROP_MEMBERSHIP		13
#define IP_DONTFRAGMENT			14
#define IP_ADD_SOURCE_MEMBERSHIP        15
#define IP_DROP_SOURCE_MEMBERSHIP       16
#define IP_BLOCK_SOURCE                 17
#define IP_UNBLOCK_SOURCE               18
#define IP_PKTINFO                      19

#ifndef __LITTLE_ENDIAN
#define __LITTLE_ENDIAN 1234
#endif

#ifndef __LITTLE_ENDIAN_BITFIELD
#define __LITTLE_ENDIAN_BITFIELD
#endif

#define _SYS_TYPES_FD_SET
#define	NBBY	8		// number of bits in a byte 
//
// Select uses bit masks of file descriptors in longs.
// These macros manipulate such bit fields (the filesystem macros use chars).
// FD_SETSIZE may be defined by the user, but the default here
// should be >= NOFILE (param.h).
 
#ifndef	FD_SETSIZE
#	define	FD_SETSIZE	64
#endif

typedef WORD in_port_t;
typedef DWORD in_addr_t;

// Standard well-defined IP protocols.  If you ever add one here, don't
//   forget to define it below. 

#define IPPROTO_IP		0		// Dummy protocol for TCP		
#define IPPROTO_ICMP	1		// Internet Control Message Protocol	
#define IPPROTO_IGMP	2		// Internet Gateway Management Protocol 
#define IPPROTO_IPIP	4		// IPIP tunnels (older KA9Q tunnels use 94) 
#define IPPROTO_TCP		6		// Transmission Control Protocol	
#define IPPROTO_EGP		8		// Exterior Gateway Protocol		
#define IPPROTO_PUP		12		// PUP protocol				
#define IPPROTO_UDP		17		// User Datagram Protocol		
#define IPPROTO_IDP		22		// XNS IDP protocol			
#define IPPROTO_RAW		255		// Raw IP packets			
#define IPPROTO_MAX	IPPROTO_RAW+1

// Standard well-known ports.  // from winsup/include/netinet/in.h 
#define IPPORT_ECHO		 7		// Echo service.  
#define IPPORT_DISCARD	 9		// Discard transmissions service.  
#define IPPORT_SYSTAT	 11		// System status service.  
#define IPPORT_DAYTIME	 13	// Time of day service.  
#define IPPORT_NETSTAT	 15	// Network status service.  
#define IPPORT_FTP	 21		// File Transfer Protocol.  
#define IPPORT_TELNET	 23		// Telnet protocol.  
#define IPPORT_SMTP		 25		// Simple Mail Transfer Protocol.  
#define IPPORT_TIMESERVER	 37	// Timeserver service.  
#define IPPORT_NAMESERVER	 42	// Domain Name Service.  
#define IPPORT_WHOIS	 43		// Internet Whois service.  
#define IPPORT_MTP	 57

#define IPPORT_TFTP		 69		// Trivial File Transfer Protocol.  
#define IPPORT_RJE	 77
#define IPPORT_FINGER	 79		// Finger service.  
#define IPPORT_TTYLINK	 87
#define IPPORT_SUPDUP	 95		// SUPDUP protocol.  


#define IPPORT_EXECSERVER	 512	// execd service.  
#define IPPORT_LOGINSERVER	 513	// rlogind service.  
#define IPPORT_CMDSERVER	 514
#define IPPORT_EFSSERVER	 520

  // UDP ports.  
#define IPPORT_BIFFUDP	 512
#define IPPORT_WHOSERVER	 513
#define IPPORT_ROUTESERVER	 520

  // Ports less than this value are reserved for privileged processes.  
#define IPPORT_RESERVED		 1024

  // Ports greater this value are reserved for (non-privileged) servers.  
#define IPPORT_USERRESERVED		 5000

#define IOCPARM_MASK    0x7f            /* parameters must be < 128 bytes */
#define IOC_VOID        0x20000000      /* no parameters */
#define IOC_OUT         0x40000000      /* copy out parameters */
#define IOC_IN          0x80000000      /* copy in parameters */

#define _IO(x,y)        (IOC_VOID|(x<<8)|y)
#define _IOR(x,y,t)     (IOC_OUT|(((long)sizeof(t)&IOCPARM_MASK)<<16)|(x<<8)|y)
#define _IOW(x,y,t)     (IOC_IN|(((long)sizeof(t)&IOCPARM_MASK)<<16)|(x<<8)|y)

#define SIOCATMARK  _IOR('s',  7, u_long)  /* at oob mark? */
#define FIONREAD    _IOR('f', 127, u_long) /* get # bytes to read */
#define FIONBIO 0x8004667e /* To be compatible with termiost version */
#define REAL_FIONBIO     _IOW('f', 126, u_long) /* set/clear non-blocking i/o */
#define FIOASYNC    _IOW('f', 125, u_long) /* set/clear async i/o */
#define SIOCSHIWAT  _IOW('s',  0, u_long)  /* set high watermark */
#define SIOCGHIWAT  _IOR('s',  1, u_long)  /* get high watermark */
#define SIOCSLOWAT  _IOW('s',  2, u_long)  /* set low watermark */
#define SIOCGLOWAT  _IOR('s',  3, u_long)  /* get low watermark */

/* Needed for if queries */
#define SIOCGIFCONF     _IOW('s', 100, struct ifconf) /* get if list */
#define SIOCGIFFLAGS    _IOW('s', 101, struct ifreq) /* Get if flags */
#define SIOCGIFADDR     _IOW('s', 102, struct ifreq) /* Get if addr */
#define SIOCGIFBRDADDR  _IOW('s', 103, struct ifreq) /* Get if broadcastaddr */
#define SIOCGIFNETMASK  _IOW('s', 104, struct ifreq) /* Get if netmask */
#define SIOCGIFHWADDR   _IOW('s', 105, struct ifreq) /* Get hw addr */
#define SIOCGIFMETRIC   _IOW('s', 106, struct ifreq) /* get metric */
#define SIOCGIFMTU      _IOW('s', 107, struct ifreq) /* get MTU size */

#define SOL_SOCKET      0xffff          /* options for socket level */

#define SO_DEBUG        0x0001          /* turn on debugging info recording */
#define SO_ACCEPTCONN   0x0002          /* socket has had listen() */
#define SO_REUSEADDR    0x0004          /* allow local address reuse */
#define SO_KEEPALIVE    0x0008          /* keep connections alive */
#define SO_DONTROUTE    0x0010          /* just use interface addresses */
#define SO_BROADCAST    0x0020          /* permit sending of broadcast msgs */
#define SO_USELOOPBACK  0x0040          /* bypass hardware when possible */
#define SO_LINGER       0x0080          /* linger on close if data present */
#define SO_OOBINLINE    0x0100          /* leave received OOB data in line */
#define SO_DONTLINGER   (u_int)(~SO_LINGER)
#define SO_PEERCRED	0x0200		/* same as getpeereid */

/*
 * Additional options.
 */
#define SO_SNDBUF       0x1001          /* send buffer size */
#define SO_RCVBUF       0x1002          /* receive buffer size */
#define SO_SNDLOWAT     0x1003          /* send low-water mark */
#define SO_RCVLOWAT     0x1004          /* receive low-water mark */
#define SO_SNDTIMEO     0x1005          /* send timeout */
#define SO_RCVTIMEO     0x1006          /* receive timeout */
#define SO_ERROR        0x1007          /* get error status and clear */
#define SO_TYPE         0x1008          /* get socket type */

typedef WORD sa_family_t;
typedef WORD in_port_t;
//Internet address. 
struct in_addr
{
  in_addr_t s_addr;
};
 //Request struct for multicast socket ops 
struct ip_mreq
{
  struct in_addr imr_multiaddr;	// IP multicast address of group 
  struct in_addr imr_interface;	// local IP address of interface 
};
struct sockaddr {
  sa_family_t		sa_family;	/* address family, AF_xxx	*/
  char			sa_data[14];	/* 14 bytes of protocol address	*/
};
#define __SOCK_SIZE__	16		// sizeof(struct sockaddr)	

struct sockaddr_in
{
  sa_family_t	 sin_family;	// Address family		
  in_port_t	 sin_port;	// Port number			
  struct in_addr sin_addr;	// Internet address		

 // // Pad to size of `struct sockaddr'. 
  unsigned char  __pad[__SOCK_SIZE__ - sizeof(sa_family_t)
			- sizeof(in_port_t) - sizeof(struct in_addr)];
};

#define sin_zero	__pad		// for BSD UNIX comp. -FvK	
#define	IN_CLASSA(a)		((((long int) (a)) & 0x80000000) == 0)
#define	IN_CLASSA_NET		0xff000000
#define	IN_CLASSA_NSHIFT	24
#define	IN_CLASSA_HOST		(0xffffffff & ~IN_CLASSA_NET)
#define	IN_CLASSA_MAX		128

#define	IN_CLASSB(a)		((((long int) (a)) & 0xc0000000) == 0x80000000)
#define	IN_CLASSB_NET		0xffff0000
#define	IN_CLASSB_NSHIFT	16
#define	IN_CLASSB_HOST		(0xffffffff & ~IN_CLASSB_NET)
#define	IN_CLASSB_MAX		65536

#define	IN_CLASSC(a)		((((long int) (a)) & 0xe0000000) == 0xc0000000)
#define	IN_CLASSC_NET		0xffffff00
#define	IN_CLASSC_NSHIFT	8
#define	IN_CLASSC_HOST		(0xffffffff & ~IN_CLASSC_NET)

#define	IN_CLASSD(a)		((((long int) (a)) & 0xf0000000) == 0xe0000000)
#define	IN_MULTICAST(a)		IN_CLASSD(a)
#define IN_MULTICAST_NET	0xF0000000

#define	IN_EXPERIMENTAL(a)	((((long int) (a)) & 0xe0000000) == 0xe0000000)
#define	IN_BADCLASS(a)		((((long int) (a)) & 0xf0000000) == 0xf0000000)

/* Address to accept any incoming messages. */
#define	INADDR_ANY		((unsigned long int) 0x00000000)

/* Address to send to all hosts. */
#define	INADDR_BROADCAST	((unsigned long int) 0xffffffff)

/* Address indicating an error return. */
#define	INADDR_NONE		0xffffffff

/* Network number for local host loopback. */
#define	IN_LOOPBACKNET		127

/* Address to loopback in software to local host.  */
#define	INADDR_LOOPBACK		0x7f000001	/* 127.0.0.1   */
#define	IN_LOOPBACK(a)		((((long int) (a)) & 0xff000000) == 0x7f000000)

/* Defines for Multicast INADDR */
#define INADDR_UNSPEC_GROUP	0xe0000000      /* 224.0.0.0   */
#define INADDR_ALLHOSTS_GROUP	0xe0000001      /* 224.0.0.1   */
#define INADDR_MAX_LOCAL_GROUP  0xe00000ff      /* 224.0.0.255 */

#define INET_ADDRSTRLEN 16
#define PTHREAD_STACK_MIN	0x4000
#define PTHREAD_CREATE_DETACHED 1

#undef INVALID_SOCKET
#define INVALID_SOCKET		(-1)
#define SOCKET_ERROR		(-1)

/*
 * Interface request structure used for socket
 * ioctl's.  All interface ioctl's must have parameter
 * definitions which begin with ifr_name.  The
 * remainder may be interface specific.
 */
#define IFNAMSIZ        44
#define IF_NAMESIZE     IFNAMSIZ
#define IFHWADDRLEN     6

struct ifreq {
  union {
    char    ifrn_name[IFNAMSIZ];   /* Unique Windows Adapter name (A GUID) */
  } ifr_ifrn;

  union {
    struct  sockaddr ifru_addr;
    struct  sockaddr ifru_broadaddr;
    struct  sockaddr ifru_dstaddr;
    struct  sockaddr ifru_netmask;
    struct  sockaddr ifru_hwaddr;
    int     ifru_flags;
    int     ifru_metric;
    int     ifru_mtu;
    int     ifru_ifindex;
    /* The space must be preallocated by the application. */
    void   *ifru_data;
    /* Pad to sizeof sockaddr_in6 for further extensions. */
    char    __ifru_pad[28];
  } ifr_ifru;
};

typedef unsigned long useconds_t;
typedef long suseconds_t;
#ifndef socklen_t
typedef int socklen_t;
#define socklen_t socklen_t
#endif

struct timeval {
  time_t      tv_sec;
  suseconds_t tv_usec;
};

struct timezone {
	int tz_minuteswest;
	int tz_dsttime;
};	


typedef	long	fd_mask;
#  define	NFDBITS	(sizeof (fd_mask) * NBBY)	// bits per mask 
#  ifndef	howmany
#	define	howmany(x,y)	(((x)+((y)-1))/(y))
#  endif

// We use a macro for fd_set so that including Sockets.h afterwards
//  can work.  
typedef	struct _types_fd_set {
	fd_mask	fds_bits[howmany(FD_SETSIZE, NFDBITS)];
} _types_fd_set;

#define fd_set _types_fd_set

#  define	FD_SET(n, p)	((p)->fds_bits[(n)/NFDBITS] |= (1L << ((n) % NFDBITS)))
#  define	FD_CLR(n, p)	((p)->fds_bits[(n)/NFDBITS] &= ~(1L << ((n) % NFDBITS)))
#  define	FD_ISSET(n, p)	((p)->fds_bits[(n)/NFDBITS] & (1L << ((n) % NFDBITS)))
#  define	FD_ZERO(p)		memset(p, 0, sizeof(fd_set) );

typedef int (*F_select) (int __n, fd_set *__readfds, fd_set *__writefds,
		 fd_set *__exceptfds, struct timeval *__timeout);
typedef int (*F_accept) (int, struct sockaddr *__peer, socklen_t *);
typedef int (*F_bind) (int, const struct sockaddr *__my_addr, socklen_t __addrlen);
typedef int (*F_connect) (int, const struct sockaddr *, socklen_t);
typedef int (*F_getpeername) (int, struct sockaddr *__peer, socklen_t *);
typedef int (*F_getsockname) (int, struct sockaddr *__addr, socklen_t *);
typedef int (*F_listen) (int, int __n);
typedef int (*F_recv) (int, void *__buff,size_t __len,int __flags);
typedef int (*F_recvfrom) (int, void *__buff, size_t __len, int __flags,
		struct sockaddr *__from, socklen_t *__fromlen);
typedef int (*F_recvmsg) (int s, struct msghdr *msg, int flags);
typedef int (*F_send) (int, const void *__buff, size_t __len, int __flags);
typedef int (*F_sendmsg) (int s, const struct msghdr *msg, int flags);
typedef int (*F_sendto) (int, const void *, size_t __len, int __flags,
	      const struct sockaddr *__to, socklen_t __tolen);
typedef int (*F_setsockopt) (int __s, int __level, int __optname, const void *optval,
		  socklen_t __optlen);
typedef int (*F_getsockopt) (int __s, int __level, int __optname, void *__optval,
		  socklen_t *__optlen);
typedef int (*F_shutdown) (int, int);
typedef int (*F_socket) (int __family, int __type, int __protocol);
typedef int (*F_socketpair) (int __domain, int __type, int __protocol, int *__socket_vec);
typedef uint32_t (*F_ntohl) (uint32_t);
typedef uint16_t (*F_ntohs) (uint16_t);
typedef uint32_t (*F_htonl) (uint32_t);
typedef uint16_t (*F_htons) (uint16_t);
typedef int (*F_inet_aton) (const char *, struct in_addr *);
typedef char* (*F_inet_ntoa) (struct in_addr);

typedef int (*F_gettimeofday) (struct  timeval*tv,struct  timezone *tz);
typedef int (*F_settimeofday) (struct  timeval*tv,struct  timezone *tz);


#define CLOCK_REALTIME			0	//??????,????????????,??UTC1970-1-1 0:0:0????,?????????????????,??????????
#define CLOCK_MONOTONIC			1	//?????????????,??????????????
#define CLOCK_PROCESS_CPUTIME_ID	2	//??????????CPU?????
#define CLOCK_THREAD_CPUTIME_ID		3	//??????????CPU?????
#define CLOCK_MONOTONIC_RAW		4
#define CLOCK_REALTIME_COARSE		5
#define CLOCK_MONOTONIC_COARSE		6
#define CLOCK_BOOTTIME			7
#define CLOCK_REALTIME_ALARM		8
#define CLOCK_BOOTTIME_ALARM		9
typedef unsigned int	clockid_t;
typedef int (*F_clock_gettime) (clockid_t clk_id, struct timespec* tp);

struct servent *getservbyname (const char *__name, const char *__proto);

//#ifdef __cplusplus
//#if __cplusplus
//}
//#endif
//#endif



extern F_pthread_create pthread_create;
extern F_pthread_self	pthread_self;
//extern F_sleep sleep;
extern F_pthread_exit pthread_exit;
extern F_pthread_join pthread_join;
extern F_pthread_getspecific pthread_getspecific;
extern F_pthread_setspecific pthread_setspecific;
extern F_pthread_key_create pthread_key_create;
extern F_pthread_key_delete pthread_key_delete;
extern F_pthread_once pthread_once;
extern F_nanosleep nanosleep;
extern F_usleep usleep;
extern F_pthread_suspend pthread_suspend;
extern F_pthread_continue pthread_continue;

extern F_pthread_mutex_destroy pthread_mutex_destroy;
extern F_pthread_mutex_init pthread_mutex_init;
extern F_pthread_mutex_lock pthread_mutex_lock;
extern F_pthread_mutex_trylock pthread_mutex_trylock;
extern F_pthread_mutex_unlock pthread_mutex_unlock;
extern F_pthread_mutexattr_destroy pthread_mutexattr_destroy;
extern F_pthread_mutexattr_init pthread_mutexattr_init;

extern F_pthread_attr_getstackaddr pthread_attr_getstack;
extern F_pthread_attr_setstackaddr pthread_attr_setstack;
extern F_pthread_attr_getstacksize pthread_attr_getstacksize;
extern F_pthread_attr_setstacksize pthread_attr_setstacksize;
extern F_pthread_attr_destroy pthread_attr_destroy;
extern F_pthread_attr_getschedparam pthread_attr_getschedparam;
extern F_pthread_attr_setschedparam pthread_attr_setschedparam;
extern F_pthread_attr_getschedpolicy pthread_attr_getschedpolicy;
extern F_pthread_attr_setschedpolicy pthread_attr_setschedpolicy;
extern F_pthread_attr_init pthread_attr_init;
//extern F_pthread_attr_getdetachstate;
extern F_pthread_attr_setdetachstate pthread_attr_setdetachstate;
//extern F_pthread_attr_getinheritsched;
//extern F_pthread_attr_setinheritsched;
//extern F_pthread_attr_getscope;
//extern F_pthread_attr_setscope;

extern F_sched_get_priority_max sched_get_priority_max;
extern F_sched_get_priority_min sched_get_priority_min;

extern F_sched_yield sched_yield;
//extern F_sched_getparam;
//extern F_sched_getscheduler;
//extern F_sched_rr_get_interval;
//extern F_sched_setparam;
//extern F_sched_setscheduler;

extern F_sem_init sem_init;
extern F_sem_wait sem_wait;
extern F_sem_post sem_post;
extern F_sem_destroy sem_destroy;

extern F_open open;
extern F_close close;
extern F_lseek lseek;
extern F_read read;
extern F_write write;
//extern F_pread pread;
//extern F_pwrite pwrite;
extern F_fcntl fcntl;
extern F_stat stat;
//extern F_remove remove;
extern F_mkdir mkdir;
extern F_rmdir rmdir;
//extern F_localtime localtime;
extern F_ioctl ioctl;

extern F_tcgetattr tcgetattr;
extern F_tcsetattr tcsetattr;
extern F_tcsendbreak tcsendbreak;
extern F_tcdrain tcdrain;
extern F_tcflush tcflush;
extern F_tcflow tcflow;
extern F_cfsetispeed cfsetispeed;
extern F_cfsetospeed cfsetospeed;
extern F_cfmakeraw	cfmakeraw;
extern F_select	select;
extern F_accept accept;
extern F_bind bind;
extern F_connect connect;
extern F_getpeername getpeername;
extern F_getsockname getsockname;
extern F_listen listen;
extern F_recv recv;
extern F_recvfrom recvfrom;
extern F_recvmsg recvmsg;
extern F_send send;
extern F_sendmsg sendmsg;
extern F_sendto sendto;
extern F_setsockopt setsockopt;
extern F_getsockopt getsockopt;
extern F_shutdown shutdown;
extern F_socket socket;
extern F_socketpair socketpair;
extern F_ntohl ntohl;
extern F_ntohs ntohs;
extern F_htonl htonl;
extern F_htons htons;
extern F_inet_aton inet_aton;
extern F_inet_ntoa inet_ntoa;

extern F_gettimeofday gettimeofday;
extern F_settimeofday settimeofday;

extern F_clock_gettime clock_gettime;

#if 1
//struct dirent
//{
//  long d_version;
//  long d_reserved[2];
//  long d_fd;
//  ino_t d_ino;
//  char d_name[255 + 1];
//};
struct dirent
{
	long d_ino; /* inode number 索引节点号 */
	off_t d_off; /* offset to this dirent 在目录文件中的偏移 */
	unsigned short d_reclen; /* length of this d_name 文件名长 */
	unsigned char d_type; /* the type of d_name 文件类型 */
	char d_name [255+1]; /* file name (null-terminated) 文件名，最长255字符 */
};

typedef long _off_t;

#pragma pack(push,4)
typedef struct __DIR
{
  /* This is first to set alignment in non _COMPILING_NEWLIB case.  */
  unsigned long __d_cookie;
  struct dirent *__d_dirent;
  char *__d_dirname;			/* directory name with trailing '*' */
  _off_t __d_position;			/* used by telldir/seekdir */
  int __d_fd;
  unsigned __d_internal;
  void *__handle;
  void *__fh;
  unsigned __flags;
} DIR;
#pragma pack(pop)
typedef DIR* (*F_opendir) (const char *);
typedef struct dirent* (*F_readdir) (DIR *);
typedef int (*F_closedir) (DIR *);

extern F_opendir opendir;
extern F_readdir readdir;
extern F_closedir closedir;

struct utimbuf
{
  time_t actime;
  time_t modtime;
};

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif
#endif//#ifndef _V_LINUX_TYPES_H_
