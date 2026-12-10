/*
 * fiwix/fs/pipefs/pipe.c
 *
 * Copyright 2018-2022, Jordi Sanfeliu. All rights reserved.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/types.h>
#include <fiwix/errno.h>
#include <fiwix/fs.h>
#include <fiwix/filesystems.h>
#include <fiwix/fs_pipe.h>
#include <fiwix/stat.h>
#include <fiwix/fcntl.h>
#include <fiwix/ioctl.h>
#include <fiwix/sleep.h>
#include <fiwix/sched.h>
#include <fiwix/stdio.h>
#include <fiwix/string.h>

int pipefs_close(struct inode *i, struct fd *f)
{
	if((f->flags & O_ACCMODE) == O_RDONLY) {
		if(!--i->u.pipefs.i_readers) {
			wakeup(&do_select);
			wakeup(&pipefs_write);
		}
	}
	if((f->flags & O_ACCMODE) == O_WRONLY) {
		if(!--i->u.pipefs.i_writers) {
			wakeup(&do_select);
			wakeup(&pipefs_read);
		}
	}
	if((f->flags & O_ACCMODE) == O_RDWR) {
		if(!--i->u.pipefs.i_readers) {
			wakeup(&do_select);
			wakeup(&pipefs_write);
		}
		if(!--i->u.pipefs.i_writers) {
			wakeup(&do_select);
			wakeup(&pipefs_read);
		}
	}
	return 0;
}

int pipefs_read(struct inode *i, struct fd *f, char *buffer, __size_t count)
{
	__size_t n, first, offset;
	char *data = i->u.pipefs.i_data;

	if(!count) return 0;
	inode_lock(i);
	while(!i->i_size) {
		inode_unlock(i);
		if(!i->u.pipefs.i_writers) return 0;
		if(f->flags & O_NONBLOCK) return -EAGAIN;
		if(sleep(&pipefs_read, PROC_INTERRUPTIBLE)) return -EINTR;
		inode_lock(i);
	}
	n = MIN(count, i->i_size);
	offset = i->u.pipefs.i_readoff;
	first = MIN(n, PIPE_BUF - offset);
	memcpy_b(buffer, data + offset, first);
	if(n > first) memcpy_b(buffer + first, data, n - first);
	i->u.pipefs.i_readoff = (offset + n) % PIPE_BUF;
	i->i_size -= n;
	inode_unlock(i);
	wakeup(&do_select);
	wakeup(&pipefs_write);
	return n;
}

int pipefs_write(struct inode *i, struct fd *f, const char *buffer, __size_t count)
{
	__size_t bytes_written;
	__size_t n, first, offset, available;
	char *data;

	bytes_written = 0;
	data = i->u.pipefs.i_data;

	while(bytes_written < count) {
		inode_lock(i);
		/* if there are no readers then send signal and return */
		if(!i->u.pipefs.i_readers) {
			inode_unlock(i);
			send_sig(current, SIGPIPE);
			return bytes_written ? (int)bytes_written : -EPIPE;
		}

		available = PIPE_BUF - i->i_size;
		n = MIN(count - bytes_written, available);
		/* A write of at most PIPE_BUF must fit in full before it starts. */
		if(n && (count > PIPE_BUF || n == count)) {
			offset = i->u.pipefs.i_writeoff;
			first = MIN(n, PIPE_BUF - offset);
			memcpy_b(data + offset, buffer + bytes_written, first);
			if(n > first) memcpy_b(data, buffer + bytes_written + first, n - first);
			bytes_written += n;
			i->u.pipefs.i_writeoff = (offset + n) % PIPE_BUF;
			i->i_size += n;
			inode_unlock(i);
			wakeup(&do_select);
			wakeup(&pipefs_read);
			continue;
		}
		inode_unlock(i);
		if(f->flags & O_NONBLOCK) return bytes_written ? (int)bytes_written : -EAGAIN;
		if(sleep(&pipefs_write, PROC_INTERRUPTIBLE))
			return bytes_written ? (int)bytes_written : -EINTR;
	}
	return bytes_written;
}

int pipefs_ioctl(struct inode *i, struct fd *f, int cmd, unsigned int arg)
{
	int errno;

	switch(cmd) {
		case FIONREAD:
			if((errno = check_user_area(VERIFY_WRITE, (void *)arg, sizeof(unsigned int)))) {
				return errno;
			}
			memcpy_b((void *)arg, &i->i_size, sizeof(unsigned int));
			break;
		default:
			return -EINVAL;
	}
	return 0;
}

__loff_t pipefs_llseek(struct inode *i, __loff_t offset)
{
	return -ESPIPE;
}

int pipefs_select(struct inode *i, struct fd *f, int flag)
{
	switch(flag) {
		case SEL_R:
			/*
			 * if !i->i_size && !i->u.pipefs.i_writers
			 * should also return 1?
			 */
			if(i->i_size || !i->u.pipefs.i_writers) {
				return 1;
			}
			break;
		case SEL_W:
			/*
			 * if i->i_size == PIPE_BUF && !i->u.pipefs.i_readers
			 * should also return 1?
			 */
			if(i->i_size < PIPE_BUF || !i->u.pipefs.i_readers) {
				return 1;
			}
			break;
	}
	return 0;
}
