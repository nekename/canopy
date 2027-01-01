# For interactive shells
if command -v starship > /dev/null; then
    [ -e ~/.config/starship.toml ] || export STARSHIP_CONFIG=/etc/starship.toml
    eval "$(starship init bash)"
else
    PS1='\u@\h:\w\$ '
fi
