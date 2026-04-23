# bash completion for mesonpretty

_mesonpretty()
{
	local cur prev words cword
	_init_completion || return

	if [[ $cur == -* ]]; then
		COMPREPLY=($(compgen -W '-C -c -o -v -q -h --color --stdout --output --verbose --quiet --help --version' -- "$cur"))
		return
	fi

	_filedir
}

complete -F _mesonpretty mesonpretty
