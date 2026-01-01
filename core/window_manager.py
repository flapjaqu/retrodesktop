import tkinter as tk
from tkinter import ttk
from typing import Dict, List, Optional

class RetroWindow:
    def __init__(self, master, title="Window", width=400, height=300):
        self.master = master
        self.title = title
        self.width = width
        self.height = height
        self.x = 0
        self.y = 0
        self.state = 'normal'  # normal, minimized, maximized
        self.decorated = True
        
        self.create_widgets()
        
    def create_widgets(self):
        # Window frame
        self.frame = ttk.Frame(
            self.master,
            style='Window.TFrame',
            borderwidth=1,
            relief='raised'
        )
        
        # Title bar
        if self.master.wm.get('window_titlebar', True):
            self.title_bar = ttk.Frame(self.frame, style='Title.TFrame')
            self.title_bar.pack(fill=tk.X)
            
            # Title label
            self.title_label = ttk.Label(
                self.title_bar,
                text=self.title,
                style='Title.TLabel'
            )
            self.title_label.pack(side=tk.LEFT, padx=4)
            
            # Window buttons
            button_frame = ttk.Frame(self.title_bar, style='Title.TFrame')
            button_frame.pack(side=tk.RIGHT)
            
            # Minimize button
            if 'min' in self.master.wm.get('window_buttons', '').split(','):
                ttk.Button(
                    button_frame,
                    text='_',
                    style='Window.TButton',
                    command=self.minimize
                ).pack(side=tk.LEFT, padx=1)
                
            # Maximize button
            if 'max' in self.master.wm.get('window_buttons', '').split(','):
                ttk.Button(
                    button_frame,
                    text='□',
                    style='Window.TButton',
                    command=self.toggle_maximize
                ).pack(side=tk.LEFT, padx=1)
                
            # Close button
            if 'close' in self.master.wm.get('window_buttons', '').split(','):
                ttk.Button(
                    button_frame,
                    text='×',
                    style='Window.TButton',
                    command=self.close
                ).pack(side=tk.LEFT, padx=1)
        
        # Client area
        self.client_area = ttk.Frame(self.frame, style='Client.TFrame')
        self.client_area.pack(fill=tk.BOTH, expand=True)
        
        # Bind events
        self.bind_events()
        
    def bind_events(self):
        # Window movement
        if hasattr(self, 'title_bar'):
            self.title_bar.bind('<ButtonPress-1>', self.start_move)
            self.title_bar.bind('<B1-Motion>', self.on_move)
            
        # Window resizing
        self.frame.bind('<Configure>', self.on_configure)
        
    def start_move(self, event):
        self._x = event.x
        self._y = event.y
        
    def on_move(self, event):
        x = self.frame.winfo_x() + (event.x - self._x)
        y = self.frame.winfo_y() + (event.y - self._y)
        self.frame.place(x=x, y=y)
        
    def on_configure(self, event):
        self.width = event.width
        self.height = event.height
        
    def minimize(self):
        self.state = 'minimized'
        self.frame.place_forget()
        
    def toggle_maximize(self):
        if self.state == 'maximized':
            self.state = 'normal'
            self.frame.place(x=self._prev_x, y=self._prev_y, 
                           width=self._prev_width, height=self._prev_height)
        else:
            self._prev_x = self.frame.winfo_x()
            self._prev_y = self.frame.winfo_y()
            self._prev_width = self.width
            self._prev_height = self.height
            
            screen_width = self.master.winfo_screenwidth()
            screen_height = self.master.winfo_screenheight()
            
            self.frame.place(x=0, y=0, width=screen_width, height=screen_height)
            self.state = 'maximized'
            
    def close(self):
        self.frame.destroy()
        if hasattr(self, 'on_close'):
            self.on_close()
            
    def show(self):
        self.frame.place(x=self.x, y=self.y, width=self.width, height=self.height)

class WindowManager:
    def __init__(self, root):
        self.root = root
        self.windows: Dict[int, RetroWindow] = {}
        self._window_counter = 0
        self._focus = None
        
        # Configure root window
        self.root.attributes('-fullscreen', True)
        self.root.configure(background='black')
        
        # Load configuration
        from config.default_config import Config
        self.config = Config()
        
        # Apply window manager settings
        self.wm = self.config.wm
        
        # Bind global keys
        self.setup_key_bindings()
        
    def create_window(self, title="Window", width=400, height=300):
        """Create a new window"""
        window = RetroWindow(self.root, title, width, height)
        window_id = self._window_counter
        self.windows[window_id] = window
        self._window_counter += 1
        
        # Position window
        window.x = (self.root.winfo_screenwidth() - width) // 2
        window.y = (self.root.winfo_screenheight() - height) // 2
        
        # Show window
        window.show()
        
        # Focus the new window
        self.focus_window(window_id)
        
        return window_id
        
    def focus_window(self, window_id):
        """Bring window to front and give it focus"""
        if window_id in self.windows:
            window = self.windows[window_id]
            window.frame.lift()
            self._focus = window_id
            
    def close_window(self, window_id):
        """Close a window"""
        if window_id in self.windows:
            self.windows[window_id].close()
            del self.windows[window_id]
            
    def setup_key_bindings(self):
        """Set up global key bindings"""
        # Mod4 (Windows/Super) key bindings
        self.root.bind('<Mod4-Return>', lambda e: self.run_command('x-terminal-emulator'))
        self.root.bind('<Mod4-F1>', lambda e: self.show_menu())
        self.root.bind('<Mod4-Tab>', lambda e: self.next_window())
        self.root.bind('<Mod4-Shift-Tab>', lambda e: self.prev_window())
        self.root.bind('<Mod4-F4>', lambda e: self.close_focused_window())
        self.root.bind('<Mod4-F5>', lambda e: self.restart())
        self.root.bind('<Escape>', lambda e: self.root.quit())
        
    def run_command(self, command):
        """Execute a shell command"""
        import subprocess
        try:
            subprocess.Popen(command, shell=True)
        except Exception as e:
            print(f"Error executing command: {e}")
            
    def show_menu(self):
        """Show the root menu"""
        print("Showing menu")
        
    def next_window(self):
        """Focus the next window"""
        if not self.windows:
            return
            
        window_ids = list(self.windows.keys())
        if not window_ids:
            return
            
        current_index = window_ids.index(self._focus) if self._focus in window_ids else -1
        next_index = (current_index + 1) % len(window_ids)
        self.focus_window(window_ids[next_index])
        
    def prev_window(self):
        """Focus the previous window"""
        if not self.windows:
            return
            
        window_ids = list(self.windows.keys())
        if not window_ids:
            return
            
        current_index = window_ids.index(self._focus) if self._focus in window_ids else 0
        prev_index = (current_index - 1) % len(window_ids)
        self.focus_window(window_ids[prev_index])
        
    def close_focused_window(self):
        """Close the currently focused window"""
        if self._focus in self.windows:
            self.close_window(self._focus)
            self._focus = None
            
    def restart(self):
        """Restart the window manager"""
        print("Restarting window manager")
        
    def run(self):
        """Start the window manager"""
        self.root.mainloop()
