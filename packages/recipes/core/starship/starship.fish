if status is-interactive
    test -e ~/.config/starship.toml; or set -gx STARSHIP_CONFIG /etc/starship.toml
    starship init fish | source
end
