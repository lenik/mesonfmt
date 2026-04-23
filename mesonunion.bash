# bash completion for mesonunion

_mesonunion()
{
	local cur prev words cword
	_init_completion || return

	if [[ $cur == -* ]]; then
		COMPREPLY=($(compgen -W '-p -v -q -h --preserve --verbose --quiet --help --version' -- "$cur"))
		return
	fi

	_filedir
}

complete -F _mesonunion mesonunion
