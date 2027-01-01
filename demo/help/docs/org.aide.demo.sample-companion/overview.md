# Sample Companion Plugin

The **Sample Companion** plugin adds lines to the note of the **Sample**
plugin. It comes with the demo and is on when the demo starts.

While it runs, the Sample Companion plugin adds:

- a **Sample Companion** submenu to the **Demo** menu, with these commands:
    - **Add Line to Sample Note** adds a line at the end of the note in the
      **Sample Notes** tool window. Choose the line on the
      [Sample Companion settings page](settings.md).
    - **Show Sample Note in Log** writes the note to the notification log.
- a **Sample Companion** page in the Settings dialog; see
  [Sample Companion settings](settings.md).

## It needs the Sample plugin

The Sample Companion plugin runs only while the Sample plugin runs. On the
**Plugins** page of the Settings dialog, its details list **Sample** under
**Depends on**.

It also uses a plugin named `org.aide.demo.sample-extras` if that plugin is
there. The demo doesn't come with it, so the details show it as missing and
optional; the Sample Companion plugin runs without it.

## Turning it on or off needs a restart

The Sample Companion plugin starts and stops only with the demo. When you turn
it off or on, or turn off the Sample plugin it needs, and click **Apply**, the
Plugins page tells you that the change takes effect after a restart. Until
then nothing changes: both plugins keep running, and a warning banner above the
list names the plugins whose change waits for the restart. Restart the demo to
apply it.
