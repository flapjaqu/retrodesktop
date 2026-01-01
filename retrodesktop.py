#!/usr/bin/python3
# main.py
import tkinter as tk
from tkinter import ttk
import math
import time
from typing import List, Dict, Optional, Tuple
import os
import json

class RetroDesktop:
    def __init__(self, root: tk.Tk):
        self.root = root
        self.root.title("Retro Desktop Environment")
        self.root.attributes('-fullscreen', True)
        self.root.configure(bg='#000000')
        
        # Load configuration
        self.config = self.load_config()
        
        # Setup styles
        self.setup_styles()
        
        # Main container
        self.main_frame = ttk.Frame(root, style='Main.TFrame')
        self.main_frame.pack(fill=tk.BOTH, expand=True)
        
        # Clock menu
        self.clock_menu_active = False
        self.clock_menu = None
        
        # Desktop icons
        self.setup_desktop_icons()
        
        # Bind right-click for global menu
        self.root.bind('<Button-3>', self.show_global_menu)
        
        # Status bar
        self.setup_status_bar()
        
    def load_config(self) -> dict:
        """Load configuration from file or create default"""
        config_path = os.path.expanduser('~/.config/retro_desktop/config.json')
        default_config = {
            'theme': {
                'bg': '#1a1a1a',
                'fg': '#00ff00',
                'accent': '#ff5500',
                'font': 'Courier 10'
            },
            'apps': {
                'terminal': 'x-terminal-emulator',
                'file_manager': 'thunar',
                'web_browser': 'firefox'
            }
        }
        
        try:
            os.makedirs(os.path.dirname(config_path), exist_ok=True)
            if os.path.exists(config_path):
                with open(config_path, 'r') as f:
                    return json.load(f)
            return default_config
        except Exception:
            return default_config
    
    def setup_styles(self):
        """Configure ttk styles"""
        style = ttk.Style()
        style.theme_use('clam')
        
        # Main frame style
        style.configure(
            'Main.TFrame',
            background=self.config['theme']['bg']
        )
        
        # Button style
        style.configure(
            'Retro.TButton',
            background='#2a2a2a',
            foreground=self.config['theme']['fg'],
            font=self.config['theme']['font'],
            borderwidth=2,
            relief='raised'
        )
        style.map(
            'Retro.TButton',
            background=[('active', self.config['theme']['accent'])],
            foreground=[('active', '#000000')]
        )
        
        # Label style
        style.configure(
            'Retro.TLabel',
            background=self.config['theme']['bg'],
            foreground=self.config['theme']['fg'],
            font=self.config['theme']['font']
        )
        
    def setup_desktop_icons(self):
        """Create desktop icons"""
        icons = [
            {'name': 'Terminal', 'command': self.config['apps']['terminal']},
            {'name': 'Files', 'command': self.config['apps']['file_manager']},
            {'name': 'Web', 'command': self.config['apps']['web_browser']}
        ]
        
        for i, icon in enumerate(icons):
            btn = ttk.Button(
                self.main_frame,
                text=icon['name'],
                style='Retro.TButton',
                command=lambda cmd=icon['command']: self.launch_app(cmd)
            )
            btn.place(x=20 + (i * 120), y=20, width=100, height=100)
    
    def setup_status_bar(self):
        """Create status bar at bottom of screen"""
        status_bar = ttk.Frame(self.root, style='Main.TFrame')
        status_bar.pack(side=tk.BOTTOM, fill=tk.X)
        
        # Clock
        self.clock_label = ttk.Label(
            status_bar,
            text=time.strftime('%H:%M:%S'),
            style='Retro.TLabel'
        )
        self.clock_label.pack(side=tk.RIGHT, padx=10)
        
        # Update clock every second
        self.update_clock()
    
    def update_clock(self):
        """Update the clock display"""
        self.clock_label.config(text=time.strftime('%H:%M:%S'))
        self.root.after(1000, self.update_clock)
    
    def show_global_menu(self, event):
        """Show the global context menu"""
        menu = tk.Menu(self.root, tearoff=0)
        menu.add_command(label="Applications", command=self.show_clock_menu)
        menu.add_command(label="Settings", command=self.show_settings)
        menu.add_separator()
        menu.add_command(label="Exit", command=self.root.quit)
        
        try:
            menu.tk_popup(event.x_root, event.y_root)
        finally:
            menu.grab_release()
    
    def show_clock_menu(self):
        """Show the circular clock menu"""
        if self.clock_menu_active:
            if self.clock_menu:
                self.clock_menu.destroy()
                self.clock_menu = None
            self.clock_menu_active = False
            return
        
        self.clock_menu_active = True
        self.clock_menu = tk.Canvas(
            self.root,
            width=400,
            height=400,
            bg='#1a1a1a',
            highlightthickness=0
        )
        
        # Position in center of screen
        x = (self.root.winfo_screenwidth() // 2) - 200
        y = (self.root.winfo_screenheight() // 2) - 200
        self.clock_menu.place(x=x, y=y)
        
        # Draw clock face
        center_x, center_y = 200, 200
        radius = 150
        
        # Draw clock face
        self.clock_menu.create_oval(
            center_x - radius,
            center_y - radius,
            center_x + radius,
            center_y + radius,
            outline=self.config['theme']['accent'],
            width=2
        )
        
        # Add clock numbers/app categories
        categories = [
            "System", "Internet", "Office", "Graphics",
            "Audio", "Video", "Games", "Tools",
            "Settings", "Help", "Terminal", "Exit"
        ]
        
        for i in range(12):
            angle = math.radians(i * 30 - 60)
            x = center_x + (radius - 30) * math.cos(angle)
            y = center_y + (radius - 30) * math.sin(angle)
            
            # Draw category label
            self.clock_menu.create_text(
                x, y,
                text=categories[i],
                fill=self.config['theme']['fg'],
                font=('Courier', 10, 'bold')
            )
            
            # Bind click event to category
            self.clock_menu.tag_bind(
                f"category_{i}",
                '<Button-1>',
                lambda e, cat=categories[i]: self.on_category_select(cat)
            )
        
        # Close button
        close_btn = ttk.Button(
            self.clock_menu,
            text="X",
            style='Retro.TButton',
            command=self.show_clock_menu
        )
        close_btn.place(x=370, y=10, width=20, height=20)
        
        # Bind escape key to close
        self.root.bind('<Escape>', lambda e: self.show_clock_menu())
    
    def on_category_select(self, category: str):
        """Handle category selection from clock menu"""
        print(f"Selected category: {category}")
        # Here you would show the apps for the selected category
        # For now, just show a message
        self.show_message(f"Opening {category}...")
    
    def show_message(self, text: str):
        """Show a temporary message to the user"""
        msg = ttk.Label(
            self.root,
            text=text,
            style='Retro.TLabel',
            background='#1a1a1a',
            foreground=self.config['theme']['accent'],
            font=('Courier', 14, 'bold')
        )
        msg.place(
            x=(self.root.winfo_screenwidth() - 200) // 2,
            y=self.root.winfo_screenheight() - 100,
            width=200,
            height=30
        )
        self.root.after(2000, msg.destroy)
    
    def show_settings(self):
        """Show settings dialog"""
        settings = tk.Toplevel(self.root)
        settings.title("Settings")
        settings.geometry("400x300")
        settings.configure(bg=self.config['theme']['bg'])
        
        # Add settings controls here
        ttk.Label(
            settings,
            text="Theme Settings",
            style='Retro.TLabel'
        ).pack(pady=10)
        
        # Example color picker
        ttk.Label(
            settings,
            text="Accent Color:",
            style='Retro.TLabel'
        ).pack()
        
        color_var = tk.StringVar(value=self.config['theme']['accent'])
        color_entry = ttk.Entry(settings, textvariable=color_var)
        color_entry.pack(pady=5)
        
        def save_settings():
            self.config['theme']['accent'] = color_var.get()
            self.setup_styles()
            settings.destroy()
            self.show_message("Settings saved")
            
            # Save to config file
            config_path = os.path.expanduser('~/.config/retro_desktop/config.json')
            os.makedirs(os.path.dirname(config_path), exist_ok=True)
            with open(config_path, 'w') as f:
                json.dump(self.config, f, indent=2)
        
        ttk.Button(
            settings,
            text="Save",
            style='Retro.TButton',
            command=save_settings
        ).pack(pady=20)
    
    def launch_app(self, command: str):
        """Launch an application"""
        import subprocess
        try:
            subprocess.Popen(command, shell=True)
        except Exception as e:
            self.show_message(f"Error: {str(e)}")

def main():
    root = tk.Tk()
    app = RetroDesktop(root)
    root.mainloop()

if __name__ == "__main__":
    main()
