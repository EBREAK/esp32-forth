#ifndef _FORTH_DEFS_H_
#define _FORTH_DEFS_H_

#define FORTH_BAD_PATTERN 0xBAADD001
#define FORTH_STACK_DEPTH 128
#define FORTH_TOS_INIT 0xDEADBEEF
#define FORTH_RAM_SIZE (64 * 1024)

#define FO_NOOP 0
#define FO_HALT 1
#define FO_EQCHK 2
#define FO_PZCHK 3

#define FO_EXIT 16
#define FO_CALL 17


#endif
