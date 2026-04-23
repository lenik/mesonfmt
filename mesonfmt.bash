# bash completion for mesonfmt

_mesonfmt()
{
	local cur prev words cword
	_init_completion || return

	if [[ $cur == -* ]]; then
		COMPREPLY=($(compgen -W '-v -q -h -p --verbose --quiet --help --color --preserve --version' -- "$cur"))
		return
	fi

	_filedir
}

complete -F _mesonfmt mesonfmt
