# Keyboard-based trigger

The `wrong8007` module can trigger actions when a specific **phrase** is typed on the keyboard.

* **Case-sensitive** matching. `"nuke"` is different from `"NUKE"`.
* Matches **exactly** as typed, without ignoring spaces or punctuation.
* Phrases with a repeated beginning match too (`"aab"` typed as `"aaab"`).
* Phrases hold up to 128 bytes.

```
options wrong8007 exec=/usr/local/sbin/wrong8007-action phrase="correct horse battery"
```

## Limitations

* Matches the characters the kernel's console keymap resolves keys to. X11 and Wayland layouts don't change them. Keep the console keymap on the layout you type with (`localectl set-keymap`).
* Each key must resolve to a single Latin-1 character. Special keys (Shift, Ctrl, arrows and F-keys) are ignored.
* Dead-key and Compose compositions are invisible to the keyboard notifier and cannot be matched.
* Requires the phrase to be typed **without mistakes**. A wrong key restarts the match.
* Does not capture keys from remote sessions.

> [!CAUTION]
> The phrase fires wherever you type it. That includes desktop applications, terminals and login prompts. Pick a phrase you never type by accident.
