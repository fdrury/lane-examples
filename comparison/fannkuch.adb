--  fannkuch-redux, single-threaded, same algorithm as Lane's fannkuch.lane
--  and fannkuch.c. GNAT's default checks (index, range, overflow) stay on.
with Ada.Text_IO;
with Ada.Command_Line;

procedure Fannkuch is
   subtype Index is Integer range 0 .. 15;
   type Board is array (Index) of Integer;
   N : constant Integer :=
     (if Ada.Command_Line.Argument_Count > 0
      then Integer'Value (Ada.Command_Line.Argument (1)) else 10);
   Perm, Count, Flipped : Board := (others => 0);
   Rotated : Integer := N;
   Checksum, Perms : Long_Long_Integer := 0;
   Max_Flips, Flips, Lo, Hi, T, First : Integer := 0;
begin
   for I in 0 .. N - 1 loop
      Perm (I) := I;
   end loop;
   loop
      Flipped := Perm;
      while Rotated > 1 loop
         Count (Rotated - 1) := Rotated;
         Rotated := Rotated - 1;
      end loop;
      Flips := 0;
      while Flipped (0) /= 0 loop
         Lo := 0;
         Hi := Flipped (0);
         while Lo < Hi loop
            T := Flipped (Lo);
            Flipped (Lo) := Flipped (Hi);
            Flipped (Hi) := T;
            Lo := Lo + 1;
            Hi := Hi - 1;
         end loop;
         Flips := Flips + 1;
      end loop;
      Max_Flips := Integer'Max (Max_Flips, Flips);
      if Perms mod 2 = 0 then
         Checksum := Checksum + Long_Long_Integer (Flips);
      else
         Checksum := Checksum - Long_Long_Integer (Flips);
      end if;
      loop
         if Rotated = N then
            Ada.Text_IO.Put_Line (Long_Long_Integer'Image (Checksum) (2 .. Long_Long_Integer'Image (Checksum)'Last));
            Ada.Text_IO.Put_Line ("Pfannkuchen(" & Integer'Image (N) (2 .. Integer'Image (N)'Last)
              & ") = " & Integer'Image (Max_Flips) (2 .. Integer'Image (Max_Flips)'Last));
            return;
         end if;
         First := Perm (0);
         for I in 0 .. Rotated - 1 loop
            Perm (I) := Perm (I + 1);
         end loop;
         Perm (Rotated) := First;
         Count (Rotated) := Count (Rotated) - 1;
         exit when Count (Rotated) > 0;
         Rotated := Rotated + 1;
      end loop;
      Perms := Perms + 1;
   end loop;
end Fannkuch;
