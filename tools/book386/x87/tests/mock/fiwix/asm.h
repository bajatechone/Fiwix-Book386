/* No privileged instructions in the host test. */
#define SAVE_FLAGS(x) ((x) = 0)
#define CLI() ((void)0)
#define RESTORE_FLAGS(x) ((void)(x))
