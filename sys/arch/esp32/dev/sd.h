#ifndef _SD_H
#define _SD_H

#include <sys/disk.h>

#ifdef KERNEL
extern int      sdopen(dev_t dev, int flag, int mode);
extern int      sdclose(dev_t dev, int flag, int mode);
extern int      sdread(dev_t dev, struct uio *uio, int flag);
extern int      sdwrite(dev_t dev, struct uio *uio, int flag);
extern void     sdstrategy(struct buf *bp);
extern daddr_t  sdsize(dev_t dev);
extern int      sdioctl(dev_t dev, u_int cmd, caddr_t addr, int flag);

#define SD_CMAJOR       19
#endif /* KERNEL */

#endif /* _SD_H */
