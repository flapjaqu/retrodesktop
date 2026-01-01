import os
from pathlib import Path

class Config:
    def __init__(self):
        # Paths
        self.config_dir = Path.home() / '.config' / 'retrodesktop'
        self.theme_dir = self.config_dir / 'themes'
        self.icon_dir = self.config_dir / 'icons'
        
        # Create necessary directories
        os.makedirs(self.config_dir, exist_ok=True)
        os.makedirs(self.theme_dir, exist_ok=True)
        os.makedirs(self.icon_dir, exist_ok=True)
        
        # Default theme
        self.theme = {
            'background': '#1a1a1a',
            'foreground': '#00ff00',
            'accent': '#ff5500',
            'border': '#333333',
            'font': 'fixed',
            'font_size': 10,
            'padding': 2,
            'margin': 2,
            'border_width': 1,
        }
        
        # Window manager settings
        self.wm = {
            'focus_follows_mouse': True,
            'click_to_focus': False,
            'window_border': 1,
            'window_titlebar': True,
            'window_titlebar_height': 20,
            'window_buttons': 'min,max,close',
            'workspaces': 4,
        }
        
        # Menu settings
        self.menu = {
            'show_icons': True,
            'icon_size': 16,
            'item_height': 20,
            'width': 200,
        }
        
        # Taskbar settings
        self.taskbar = {
            'enabled': True,
            'position': 'bottom',
            'height': 24,
            'show_workspaces': True,
            'show_clock': True,
            'clock_format': '%H:%M',
        }
        
        # Key bindings (similar to Fluxbox)
        self.keys = {
            'Mod4+Return': 'x-terminal-emulator',
            'Mod4+F1': 'retrodesktop-menu',
            'Mod4+Tab': 'next_window',
            'Mod4+Shift+Tab': 'prev_window',
            'Mod4+F4': 'close_window',
            'Mod4+F5': 'restart_wm',
            'Mod4+F12': 'lock_screen',
        }

    def save(self):
        """Save configuration to file"""
        import json
        with open(self.config_dir / 'config.json', 'w') as f:
            json.dump({
                'theme': self.theme,
                'wm': self.wm,
                'menu': self.menu,
                'taskbar': self.taskbar,
                'keys': self.keys,
            }, f, indent=2)

    def load(self):
        """Load configuration from file"""
        config_file = self.config_dir / 'config.json'
        if config_file.exists():
            import json
            with open(config_file, 'r') as f:
                data = json.load(f)
                self.theme.update(data.get('theme', {}))
                self.wm.update(data.get('wm', {}))
                self.menu.update(data.get('menu', {}))
                self.taskbar.update(data.get('taskbar', {}))
                self.keys.update(data.get('keys', {}))
