# bash completion for mesonpretty

_mesonpretty()
{
	local cur prev words cword
	_init_completion || return

	if [[ $cur == -* ]]; then
		COMPREPLY=($(compgen -W '-v -q -h --verbose --quiet --help --color --version' -- "$cur"))
		return
	fi

	_filedir
}

complete -F _mesonpretty mesonpretty
