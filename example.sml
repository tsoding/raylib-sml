(* An example that demonstrates the usage of the Raylib Bindings *)
open core
open raylib
open Random

val velocity: int = 8*2;
val WHITE:  int = 0xFFFFFFFF;
val radius: int = 20;
val balls_count = 10;
val COR = (7, 10)
val max_lifetime = 60*3;

exception TODO of string

val gen = newgen ();

(* Textures need a GPU context and sounds an audio device, so the window has to
   come up before anything is loaded. *)
val () = InitWindow 800 600 "Hello from Moscow ML my comrade"
val () = InitAudioDevice ()
val () = SetTargetFPS 60

val fruit_names = ["apple", "bloodorange", "kiwi", "lemon",
                   "orange", "peach", "strawberry", "watermelon"]

val fruits: Texture vector =
    Vector.fromList (map (fn n => LoadTexture ("assets/fruits/" ^ n ^ ".png")) fruit_names)

(* raylib restarts a Sound if it is already playing, so a handful of aliases are
   what lets several fruits land at once without cutting each other off. *)
val bounce: Sound = LoadSound "assets/bounce.ogg"
val voices: Sound vector = Vector.tabulate (8, fn _ => LoadSoundAlias bounce)
val next_voice = ref 0

fun play_bounce (): unit =
    let
        val v = Vector.sub (voices, !next_voice)
        (* a little pitch spread, otherwise a burst of hits is one flat note *)
        val pitch = 0.85 + Real.fromInt (Random.range (0, 31) gen) / 100.0
    in
        next_voice := (!next_voice + 1) mod Vector.length voices;
        SetSoundPitch v pitch;
        PlaySound v
    end

fun repeat (n: int) (x: 'a): 'a list =
    let
        fun repeat_impl (n: int) (acc: 'a list) =
            if n <= 0
            then acc
            else repeat_impl (n - 1) (x :: acc)
    in repeat_impl n [] end

fun collides_with_walls (x: int, y: int, w: int, h: int) =
    not (0 < x - radius andalso x + radius < w andalso 0 < y - radius andalso y + radius < h);

type ball = {
    x: int,
    y: int,
    dx: int,
    dy: int,
    fruit: int,
    angle: real,
    spin: real,
    lifetime: int
}

fun ball_update ({x, y, dx, dy, fruit, angle, spin, lifetime}: ball): ball option = 
    let
        val w  = GetScreenWidth ()
        val h  = GetScreenHeight ()
        val dy = dy + 1
        val nx = x + dx
        val ny = y + dy
        val (numCOR, denCOR) = COR
        val (x, dx, x_collision) = if collides_with_walls (nx, y, w, h) then (x, ~(dx*numCOR) div denCOR, true) else (nx, dx, false)
        val (y, dy, y_collision) = if collides_with_walls (x, ny, w, h) then (y, ~(dy*numCOR) div denCOR, true) else (ny, dy, false)
        val () = if x_collision orelse y_collision then play_bounce () else ()
        val angle = angle + spin
        val lifetime = lifetime + 1
    in 
      if lifetime >= max_lifetime
      then NONE
      else SOME {x = x, y = y, dx = dx, dy = dy, fruit = fruit,
                 angle = angle, spin = spin, lifetime = lifetime}
    end

fun ball_render ({x, y, fruit, angle, lifetime, ...}: ball): unit =
  let
    val alpha = 1.0 - (Real.fromInt lifetime)/(Real.fromInt max_lifetime)
    (* the fruit supplies the colour now; the tint only carries the fade *)
    val tint = ColorAlpha WHITE (Math.sqrt alpha)
    val tex = Vector.sub (fruits, fruit)
    val (_, tw, th, _, _) = tex
    val src: Rectangle = (0.0, 0.0, Real.fromInt tw, Real.fromInt th)
    val side = Real.fromInt (radius*2)
    (* DrawTexturePro spins around origin, and origin is measured from the
       destination corner. Putting both at the centre makes the fruit turn on
       the spot instead of orbiting its own top-left corner. *)
    val dst: Rectangle = (Real.fromInt x, Real.fromInt y, side, side)
    val origin: Vector2 = (Real.fromInt radius, Real.fromInt radius)
  in
    DrawTexturePro (tex, src, dst, origin, angle, tint)
  end

fun ball_random (): ball =
    let
        val w  = GetScreenWidth ()
        val h  = GetScreenHeight ()
    in {x     = Random.range (radius, w - radius)  gen,
        y     = Random.range (radius, h - radius)  gen,
        dx    = Random.range (~velocity, velocity) gen,
        dy    = Random.range (~velocity, velocity) gen,
        lifetime = 0,
        fruit = Random.range (0, Vector.length fruits) gen,
        angle = Real.fromInt (Random.range (0, 360) gen),
        (* tenths of a degree per frame, so roughly a turn every few seconds *)
        spin  = Real.fromInt (Random.range (~15, 16) gen) / 10.0}
    end

fun ball_random_at (x, y: int): ball =
    let val {dx, dy, fruit, angle, spin, lifetime, ...} = ball_random () in
        {x = x, y = y, dx = dx, dy = dy, fruit = fruit,
         angle = angle, spin = spin, lifetime = lifetime}
    end

fun loop (bs: ball list) (tutorial: bool) =
    if WindowShouldClose () then ()
    else
        let
            val (bs, tutorial) = 
              if IsMouseButtonPressed MOUSE_BUTTON_LEFT
              then (ball_random_at (GetMouseX (), GetMouseY ()) :: bs, false)
              else (bs, tutorial)
        in
            BeginDrawing ();
            ClearBackground 0xFF181818;
            if tutorial 
            then 
              let 
                val label = "Click here!" 
                val label_height = 32
                val label_width = MeasureText label label_height
                val screen_width = GetScreenWidth ()
                val screen_height = GetScreenHeight ()
                val x = (screen_width - label_width) div 2
                val y = (screen_height - label_height) div 2
              in
                DrawText label x y label_height WHITE
              end
            else app ball_render bs;
            EndDrawing ();
            loop (List.mapPartial ball_update bs) tutorial
        end

val _ =
    (loop [] true;
     Vector.app UnloadSoundAlias voices;
     UnloadSound bounce;
     Vector.app UnloadTexture fruits;
     CloseAudioDevice ();
     CloseWindow ())

(* Copyright 2026 Alexey Kutepov <reximkut@gmail.com>
 * 
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 * 
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
 * LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 * OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 * WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *)
