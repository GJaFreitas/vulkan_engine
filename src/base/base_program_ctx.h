#ifndef BASE_PROGRAM_CTX_H
#define BASE_PROGRAM_CTX_H

#include "base_core.h"
#include "base_str.h"

typedef struct
{
	u32	cwd_size;
	char	*cwd;
}
ProgramInfo;
ProgramInfo	getProgramInfo(void);
void		fetchProgramInfo(void);

/////////////////////
// Program info stuff

void	get_cwd(char **cwd, u32 *cwd_size_ptr);


#endif // !BASE_PROGRAM_CTX_H
