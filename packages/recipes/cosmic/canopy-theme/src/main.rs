//! Writes Canopy's light and dark themes for COSMIC to $XDG_CONFIG_HOME, both the choices made here and all the colours
//! that COSMIC derives from them. See docs/design.md.
use cosmic_theme::{BlurStrength, Theme, ThemeBuilder};
use palette::{Srgb, Srgba};

fn colour(hex: u32) -> Srgb {
    Srgb::<u8>::from(hex).into_format()
}

/// What both themes share: glass for what is above the wallpaper, and a thin line around the active window.
fn finish(mut theme: ThemeBuilder, background: u32, accent: u32) -> ThemeBuilder {
    theme.bg_color = Some(Srgba::from(colour(background)));
    theme.accent = Some(colour(accent));
    theme.neutral_tint = Some(colour(0x15843f));
    theme.window_hint = Some(colour(0x22b455));
    theme.active_hint = 1;
    theme.frosted = BlurStrength::Medium;
    theme.frosted_panel = true;
    theme.frosted_applets = true;
    theme.frosted_system_interface = true;
    theme
}

fn main() {
    use cosmic_config::CosmicConfigEntry;
    for (theme, builder_config, config) in [
        (finish(ThemeBuilder::light(), 0xf1f8f2, 0x15843f), ThemeBuilder::light_config(), Theme::light_config()),
        (finish(ThemeBuilder::dark(), 0x0b1f14, 0x45d65f), ThemeBuilder::dark_config(), Theme::dark_config()),
    ] {
        theme.write_entry(&builder_config.unwrap()).unwrap();
        theme.build().write_entry(&config.unwrap()).unwrap();
    }
}
