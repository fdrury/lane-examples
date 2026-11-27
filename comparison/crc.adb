--  CRC-32 bit by bit (as crc.lane and crc.c) over 10,000,000 bytes, byte i
--  being i mod 251. GNAT's default checks stay on.
with Ada.Text_IO;
with Interfaces; use Interfaces;

procedure Crc is
   Hex : constant String := "0123456789ABCDEF";

   function After (Crc : Unsigned_32; Byte : Unsigned_8) return Unsigned_32 is
      V : Unsigned_32 := Crc xor Unsigned_32 (Byte);
   begin
      for I in 1 .. 8 loop
         if (V and 1) = 1 then
            V := Shift_Right (V, 1) xor 16#EDB8_8320#;
         else
            V := Shift_Right (V, 1);
         end if;
      end loop;
      return V;
   end After;

   C : Unsigned_32 := 16#FFFF_FFFF#;
   Text : String (1 .. 8);
begin
   for I in 0 .. 9_999_999 loop
      C := After (C, Unsigned_8 (I mod 251));
   end loop;
   C := not C;
   for K in reverse Text'Range loop
      Text (K) := Hex (Integer (C and 16#F#) + 1);
      C := Shift_Right (C, 4);
   end loop;
   Ada.Text_IO.Put_Line (Text);
end Crc;
