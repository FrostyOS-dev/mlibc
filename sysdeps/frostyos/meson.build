sysdep_supported_options = {
	'posix': true,
	'glibc': true,
}

rtld_sources += files(
	'generic/generic.cpp'
)
# rtld_include_dirs += include_directories('include')

libc_sources += files(
	'generic/entry.cpp',
	'generic/generic.cpp',
    host_machine.cpu_family() + '/Signal.S'
)
# libc_include_dirs += include_directories('include')

if not no_headers
	install_headers(
		'include/abi-bits/auxv.h',
		'include/abi-bits/blkcnt_t.h',
		'include/abi-bits/blksize_t.h',
		'include/abi-bits/clockid_t.h',
		'include/abi-bits/dev_t.h',
		'include/abi-bits/errno.h',
		'include/abi-bits/fcntl.h',
		'include/abi-bits/gid_t.h',
		'include/abi-bits/ino_t.h',
		'include/abi-bits/limits.h',
		'include/abi-bits/mode_t.h',
		'include/abi-bits/nlink_t.h',
		'include/abi-bits/pid_t.h',
		'include/abi-bits/seek-whence.h',
		'include/abi-bits/signal.h',
		'include/abi-bits/stat.h',
		'include/abi-bits/uid_t.h',
		'include/abi-bits/vm-flags.h',
		'include/abi-bits/wait.h',
		'include/abi-bits/riscv-hwprobe.h',
		'include/abi-bits/sigevent.h',
		'include/abi-bits/sigval.h',
		'include/abi-bits/sa_family_t.h',
		'include/abi-bits/sockaddr_storage.h',
		'include/abi-bits/sig-limits.h',
		'include/abi-bits/suseconds_t.h',
		'include/abi-bits/access.h',
		'include/abi-bits/socklen_t.h',
		'include/abi-bits/socket.h',
		'include/abi-bits/poll.h',
		'include/abi-bits/resource.h',
		'include/abi-bits/in.h',
		'include/abi-bits/rlim_t.h',
		'include/abi-bits/utsname.h',
		'include/abi-bits/fd_set.h',
		'include/abi-bits/sem.h',
		'include/abi-bits/time.h',
		'include/abi-bits/ipc.h',
		'include/abi-bits/statvfs.h',
		'include/abi-bits/fsblkcnt_t.h',
		'include/abi-bits/fsfilcnt_t.h',
		'include/abi-bits/shm.h',
		'include/abi-bits/termios.h',
		'include/abi-bits/msg.h',
		'include/abi-bits/mqueue.h',
		'include/abi-bits/utmp-defines.h',
		'include/abi-bits/utmpx.h',
		'include/abi-bits/sigset_t.h',
		'include/abi-bits/ioctls.h',
		subdir: 'abi-bits',
		follow_symlinks: true
	)

    install_headers(
        'include/frostyos/syscall.h',
        subdir: 'frostyos',
        follow_symlinks: true,
    )

	install_headers(
		'include/asm/input.h',
		'include/asm/ioctls.h',
		'include/asm/key.h',
		'include/asm/types.h',
		'include/asm/video.h',
		'include/asm/vmtest.h',
		subdir: 'asm',
		follow_symlinks: true,
	)
endif

if not headers_only
	crtstuff = ['crt1', 'Scrt1', 'crti', 'crtn']
	foreach crtthing : crtstuff
		crtf = crtthing + '.S'
		crt_src = files(host_machine.cpu_family() / crtf)
		crt = custom_target(crtthing,
			build_by_default: true,
			command: c_compiler.cmd_array() + ['-c', '-o', '@OUTPUT@', '@INPUT@'],
			input: crt_src,
			output: crtthing + '.o',
			install: true,
			install_dir: get_option('libdir'),
		)
	endforeach

	# crt_pie = custom_target('Scrt1',
	# 	build_by_default: true,
	# 	command: c_compiler.cmd_array() + ['-c', '-o', '@OUTPUT@', '@INPUT@'],
	# 	input: 'x86_64/crt1.S',
	# 	output: 'Scrt1.o',
	# 	install: true,
	# 	install_dir: get_option('libdir')
	# )

	# crt += custom_target('crti',
	# 	build_by_default: true,
	# 	command: c_compiler.cmd_array() + ['-c', '-o', '@OUTPUT@', '@INPUT@'],
	# 	input: 'x86_64/crti.S',
	# 	output: 'crti.o',
	# 	install: true,
	# 	install_dir: get_option('libdir')
	# )

	# crt += custom_target('crtn',
	# 	build_by_default: true,
	# 	command: c_compiler.cmd_array() + ['-c', '-o', '@OUTPUT@', '@INPUT@'],
	# 	input: 'x86_64/crtn.S',
	# 	output: 'crtn.o',
	# 	install: true,
	# 	install_dir: get_option('libdir')
	# )
endif