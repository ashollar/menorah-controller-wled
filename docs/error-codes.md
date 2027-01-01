# Error codes

The app shows them in a pop-up, the log on the chip has them too. A number is never used for something else. The list with the level of each is `ERRORS` in `firmware/errors.h`, the words are `ERR` in `page/js/current.js`, and `firmware/logbook.h` writes them down.

- **Severe:** the blue and green buttons on the box flash until it is over.
- **Minor:** they flash for 3 minutes after the plug goes in, every time, until it is over or someone pressed Got it in the app. That counts for every phone, until something else is wrong with it.

| Code | What it means | What to do | Level |
| --- | --- | --- | --- |
| E101 | The voltage is under 9 or over 15.5 V. The lights stay off, and go off when it lasts 3 seconds while they are on. After that it has to be right for 30 seconds. Over 15.5 V also counts while the lights are off, after 1 second: too high is a danger to the board even then | Use a 12 V supply or battery | Severe |
| E102 | Short circuit: too much current twice in a row. The strips stay without power | Find the short, then start the menorah again | Severe |
| E103 | Too much current. The power was cut and is tried once more | Wait 2 seconds. If it was only a moment, all is well again | Severe |
| E104 | The power meter sees no voltage | Its V+ wire is missing | App only |
| E105 | The lights are on, but nothing gets power | Check the plugs of the branches, and the MOSFET | App only |
| E106 | Current flows while the MOSFET is off: it is stuck on | Unplug the menorah, change the MOSFET | Severe |
| E201 | That branch takes too much current, or was gone right after a short or a sudden spike: its own fuse in the box tripped, at the start or while lit | Unplug it. The fuse resets once it cools | Severe |
| E202 | That branch is missing | Plug it in | App only |
| E203 | That bulb is dead or missing | Change it | Minor |
| E204 | The current is not what it should be, and no test explains it | Get the log | App only |
| E205 | Measured, but no branch took any current | Nothing is plugged in, or the meter is wired wrong | App only |
| E206 | Dead LEDs or colors, found by the full self-check. The app lists the branch and the LED | Change the strip, or live with it: Got it. A new check that finds none ends it | Minor |
| E207 | A branch was plugged in while the menorah was on | Unplug the menorah before putting it together. Got it ends it | App only |
| E209 | That branch has power but gets no data: it still takes what its dark LEDs take, but doesn't light. A loose data wire or a dead first LED | Check its plug and the data wire | Minor |
| E208 | Much more current than it should, about 3 A, for a minute, and testing the branches found none: a leak across the wires, like water in a plug or a damaged cable. The lights stay on | Unplug the branches one at a time until it stops | Severe |
| E301 | No power meter, or it stopped answering | Check its wires. Without it missing branches can't be noticed | Minor |
| E302 | No clock chip | Check its wires. Without it the date is gone when the plug comes out | Minor |
| E303 | The battery of the clock is empty | Change it, CR2032 | Minor |
| E304 | No UV sensor | Check its wires. At sunset can't be picked without it. There is no message for this one | App only |
| E305 | A data line could not start | Pick another pin, in Advanced | App only |

Branches are counted from the right, seen from the front. The shamash is 5.
