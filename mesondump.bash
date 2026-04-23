# bash completion for mesondump

_mesondump()
{
	local cur prev words cword
	_init_completion || return

	if [[ $cur == -* ]]; then
		COMPREPLY=($(compgen -W '-v -q -h --verbose --quiet --help --version' -- "$cur"))
		return
	fi

	_filedir
}

complete -F _mesondump mesondump
