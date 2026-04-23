# bash completion for mesonfmt

_mesonfmt()
{
	local cur prev words cword
	_init_completion || return

	if [[ $cur == -* ]]; then
		COMPREPLY=($(compgen -W '-C -c -o -v -q -h -p --color --stdout --output --verbose --quiet --help --preserve --version' -- "$cur"))
		return
	fi

	_filedir
}

complete -F _mesonfmt mesonfmt
