# Error codes

The app shows them in a pop-up, the log on the chip has them too. A number is never used for something else. Written in `page/js/popups.js`, `wrongOf()` in `page/js/current.js`, and `firmware/logbook.h`.

| Code | What it means | What to do | Box flashes |
| --- | --- | --- | --- |
| E101 | The voltage is under 9 or over 15.5 V. The lights stay off | Use a 12 V supply or battery | Yes |
| E102 | Short circuit: too much current twice in a row. The strips stay without power | Find the short, then start the menorah again | Yes |
| E103 | Too much current. The power was cut and is tried once more | Wait 2 seconds. If it was only a moment, all is well again | Yes |
| E104 | The power meter sees no voltage | Its V+ wire is missing | |
| E105 | The lights are on, but nothing gets power | Check the plugs of the branches, and the MOSFET | |
| E201 | That branch takes too much current, or was gone right after a short | Unplug it | Yes |
| E202 | That branch is missing | Plug it in | |
| E203 | That bulb is dead or missing | Change it | |
| E204 | The current is not what it should be, and no test explains it | Get the log | |
| E205 | Measured, but no branch took any current | Nothing is plugged in, or the meter is wired wrong | |
| E301 | No power meter, or it stopped answering | Check its wires. Without it missing branches can't be noticed | |
| E302 | No clock chip | Check its wires. Without it the date is gone when the plug comes out | |
| E303 | The battery of the clock is empty | Change it, CR2032 | For 3 minutes |
| E304 | No UV sensor | Check its wires. Without it nothing happens at sunset | |
| E305 | A data line could not start | Pick another pin, in Advanced | |

Branches are counted from the right, seen from the front. The shamash is 5.
