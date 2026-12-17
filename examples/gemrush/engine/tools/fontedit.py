import tkinter as tk
from tkinter import ttk, messagebox
import re

DEFAULT_FONT = """
0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF,
0x79EF, 0x7249, 0x7BEF, 0x7BCF, 0x2BED, 0x6BAE,
0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED,
0x7497, 0x126A, 0x5BAD, 0x4927, 0x5FED, 0x6B6D,
0x2B6A, 0x6BA4, 0x2B73, 0x6BAD, 0x388E, 0x7492,
0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7,
0x01C0, 0x2482
"""

CHARACTERS = (
    list("0123456789")
    + list("ABCDEFGHIJKLMNOPQRSTUVWXYZ")
    + ["-", "!"]
)

class FontEditor:
    def __init__(self, root):
        self.root = root
        self.root.title("gemrush font editor")
        self.root.geometry("850x650")
        self.root.minsize(700, 550)

        self.font = []
        self.current = 0
        self.pixel_buttons = []

        self.build_ui()
        self.load_font()

    def build_ui(self):
        main = ttk.Frame(self.root, padding=12)
        main.pack(fill="both", expand=True)

        ttk.Label(
            main,
            text="gemrush font editor",
            font=("Arial", 18, "bold")
        ).pack(anchor="w", pady=(0, 10))

        ttk.Label(
            main,
            text="font data:"
        ).pack(anchor="w")

        self.hex_text = tk.Text(
            main,
            height=6,
            font=("Consolas", 11),
            wrap="word"
        )
        self.hex_text.pack(fill="x", pady=5)

        controls = ttk.Frame(main)
        controls.pack(fill="x", pady=5)

        ttk.Button(
            controls,
            text="load / update Font",
            command=self.load_font
        ).pack(side="left", padx=(0, 5))

        ttk.Button(
            controls,
            text="copy",
            command=self.copy_font
        ).pack(side="left", padx=5)

        ttk.Button(
            controls,
            text="reset",
            command=self.reset_font
        ).pack(side="left", padx=5)

        ttk.Separator(main).pack(fill="x", pady=12)

        editor = ttk.Frame(main)
        editor.pack(fill="both", expand=True)

        left = ttk.Frame(editor)
        left.pack(side="left", fill="y", padx=(0, 25))

        ttk.Label(
            left,
            text="chars",
            font=("Arial", 12, "bold")
        ).pack(anchor="w", pady=(0, 8))

        self.character_list = tk.Listbox(
            left,
            width=12,
            height=20,
            font=("Consolas", 12),
            exportselection=False
        )
        self.character_list.pack(fill="y", expand=True)
        self.character_list.bind(
            "<<ListboxSelect>>",
            self.select_character
        )

        right = ttk.Frame(editor)
        right.pack(side="left", fill="both", expand=True)

        self.character_label = ttk.Label(
            right,
            text="character: 0",
            font=("Arial", 16, "bold")
        )
        self.character_label.pack(pady=(5, 15))

        self.canvas_frame = ttk.Frame(right)
        self.canvas_frame.pack(pady=10)

        for row in range(5):
            button_row = []

            for col in range(3):
                button = tk.Button(
                    self.canvas_frame,
                    width=5,
                    height=2,
                    bg="#252525",
                    activebackground="#555555",
                    relief="flat",
                    command=lambda r=row, c=col: self.toggle_pixel(r, c)
                )
                button.grid(
                    row=row,
                    column=col,
                    padx=5,
                    pady=5
                )

                button_row.append(button)

            self.pixel_buttons.append(button_row)

        self.hex_value_label = ttk.Label(
            right,
            text="hex: 0x0000",
            font=("Consolas", 14, "bold")
        )
        self.hex_value_label.pack(pady=15)

        navigation = ttk.Frame(right)
        navigation.pack(pady=20)

        ttk.Button(
            navigation,
            text="< previous",
            command=self.previous_character
        ).pack(side="left", padx=5)

        ttk.Button(
            navigation,
            text="next >",
            command=self.next_character
        ).pack(side="left", padx=5)

        ttk.Separator(main).pack(fill="x", pady=10)

        self.status = ttk.Label(
            main,
            text="ready",
            foreground="gray"
        )
        self.status.pack(anchor="w")

    def load_font(self):
        text = self.hex_text.get("1.0", "end").strip()

        values = re.findall(
            r"0[xX][0-9a-fA-F]+",
            text
        )

        if not values:
            messagebox.showerror(
                "invalid font",
                "no hexadecimal values found"
            )
            return

        remaining = re.sub(
            r"0[xX][0-9a-fA-F]+",
            "",
            text
        )

        if re.search(r"[^,\s{};]", remaining):
            messagebox.showerror(
                "invalid font",
                "font contains invalid chars"
            )
            return

        self.font = [int(v, 16) & 0xFFFF for v in values]

        self.current = min(self.current, len(self.font) - 1)

        self.update_character_list()
        self.update_editor()

        self.status.config(
            text=f"loaded {len(self.font)} glyphs"
        )

    def update_character_list(self):
        self.character_list.delete(0, tk.END)

        for i in range(len(self.font)):
            if i < len(CHARACTERS):
                char = CHARACTERS[i]
            else:
                char = f"#{i}"

            self.character_list.insert(
                tk.END,
                f"{i:02d}  {char}"
            )

        if self.font:
            self.character_list.selection_clear(0, tk.END)
            self.character_list.selection_set(self.current)
            self.character_list.see(self.current)

    def select_character(self, event=None):
        selection = self.character_list.curselection()

        if not selection:
            return

        self.current = selection[0]
        self.update_editor()

    def update_editor(self):
        if not self.font:
            return

        value = self.font[self.current]

        if self.current < len(CHARACTERS):
            char = CHARACTERS[self.current]
        else:
            char = f"#{self.current}"

        self.character_label.config(
            text=f"character: {char}  (index {self.current})"
        )

        for row in range(5):
            for col in range(3):
                bit = 14 - (row * 3 + col)
                enabled = bool(value & (1 << bit))

                self.pixel_buttons[row][col].config(
                    bg="#0F172A" if enabled else "#A3A3A3"
                )

        self.hex_value_label.config(
            text=f"Hex: 0x{value:04X}"
        )

    def toggle_pixel(self, row, col):
        if not self.font:
            return

        bit = 14 - (row * 3 + col)
        mask = 1 << bit

        self.font[self.current] ^= mask

        self.update_editor()
        self.update_hex_text()

    def update_hex_text(self):
        values = [
            f"0x{value:04X}"
            for value in self.font
        ]

        output = ", ".join(values)

        self.hex_text.delete("1.0", tk.END)
        self.hex_text.insert("1.0", output)

        self.status.config(
            text=f"edited glyph {self.current} font has {len(self.font)} glyphs"
        )

    def previous_character(self):
        if not self.font:
            return

        self.current = (self.current - 1) % len(self.font)

        self.update_character_list()
        self.update_editor()

    def next_character(self):
        if not self.font:
            return

        self.current = (self.current + 1) % len(self.font)

        self.update_character_list()
        self.update_editor()

    def copy_font(self):
        if not self.font:
            return

        output = ", ".join(
            f"0x{value:04X}"
            for value in self.font
        )

        self.root.clipboard_clear()
        self.root.clipboard_append(output)
        self.root.update()

        self.status.config(
            text="font copied to clipboard"
        )

    def reset_font(self):
        if not messagebox.askyesno(
            "reset font",
            "restore the original font?"
        ):
            return

        self.hex_text.delete("1.0", tk.END)
        self.hex_text.insert("1.0", DEFAULT_FONT)

        self.current = 0
        self.load_font()

if __name__ == "__main__":
    root = tk.Tk()
    app = FontEditor(root)
    root.mainloop()
