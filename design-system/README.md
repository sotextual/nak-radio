# Nak

Nak is a radio for a child whose parent works far away. The child turns a dial to a moment, such as Bedtime, and hears a message their parent recorded. "Nak" is short for *anak*, what a Filipino parent calls their child.

## The idea: two circles, one line

One circle is the voice. One circle is the hand. They are the same size, because the person who speaks and the person who listens matter equally. One line joins them, and it runs off both edges, because the other half of the story is somewhere else.

Two circles in a rounded box also recall a cassette. Before mobile phones, Filipino mothers in the UK and their children sent each other [letters and cassette tapes](https://research.gold.ac.uk/id/eprint/14485) (Madianou and Miller, 2011).

## Five principles

1. **One move, one meaning.** The dial chooses. The heart answers. The light says a voice is waiting. Nothing has a second job.
2. **Calm by default.** The radio has no alerts, streaks, counts or countdowns. A message can wait, and so can the parent. There's no deadline.
3. **Empty is honest.** A moment with no message plays soft static. It keeps its place on the dial and is never hidden or filled with something else.
4. **Say where the voice is.** Always tell the parent whether the child can hear the message yet.
5. **Show how it's made.** Screws are visible, layers are real, and letters are cut through and not printed on.

## Color

**Blue stays still. White moves. Amber speaks.**

A child who learns this once can use any object in the line. White is only for something you can turn or press. Amber is only for a waiting voice. Amber on white is too weak to read, so never set text in it, and always say the same thing in words nearby.

## Type

Lexend, in Regular and Semibold. It was designed to make reading easier, and its wide, simple letters stay clear when cut into plastic. Most evidence for its benefit comes from its own designer, so treat that as a reason to test it and not as proof.

## Shape

| Measure | On the object | On screen |
|---|---|---|
| Circle | 70 mm | radius 35 px for pills and panels |
| House gap | 12 mm | 12 px |
| Line pitch | 5 mm | drawing only |
| Line width | 2.6 mm | drawing only |
| Height of the Line | 47 mm above the base | the middle of the radio |

There are no other curves. If a new part needs a corner, take it from the circle.

## Sound

Static is soft, starts with a short fade, and means an empty moment. A voice plays as it was recorded, with no music or chime under it. Leave 3 seconds after each message, so the child can answer it or sit with it.

## Motion

Things move only when a hand moves them. The slow pulse of the light is the one exception.

## Words

Write what a child would say.

| Say | Don't say |
|---|---|
| message | content, file, clip |
| the parent who's away | user, sender |
| Your child can't hear it yet | Upload pending |
| There's no deadline | Reminder: you haven't recorded |

The dial words are Morning, Homework, Miss you, Proud, Story, Song, Bedtime and Surprise.

**A note for engineers:** in computer networks, a NAK means "message not received". The heart button sends the opposite, an ACK: "I heard you".

## What works now, and what waits

| Part of the look | First version | Custom circuit board version |
|---|---|---|
| Pale face with dark lines | A separate 3D-printed face, with lines cut through to the darker body | The face itself is a circuit board in the same outline |
| Gold lines | Not yet | Gold copper, for decoration only, not connected to anything |
| Working circuits | Behind the face, inside the case | On the back, inside the case |
| Visible screws | Yes | Yes |
| White dial with cut words | Yes, printed in two colors | Same dial |
| Slow pulse, pause after a message, play again | On screen only | Needs a code change, not a new board |

The case is meant to stay the same, so the new face should fit the same four screws. This hasn't been tried with a real board.

## Never

- Don't make the two circles different sizes.
- Don't add a third color to make something stand out. Remove something.
- Don't use amber for a low battery, an error or a sale.
- Don't put a screen on the child's radio.
- Don't leave live circuits where a child can touch them.

## Not proven yet

This system has been tested on screen and in simulation. The case hasn't been printed, and no child has used the radio. Someone qualified should check the case before a child uses it.
