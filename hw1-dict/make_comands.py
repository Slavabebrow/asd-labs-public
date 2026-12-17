import sys

def convert_keys_to_commands(input_keys_file: str, output_commands_file: str):
    with open(input_keys_file, "r", encoding="utf-8") as f:
        keys = [line.strip() for line in f if line.strip()]

    with open(output_commands_file, "w", encoding="utf-8") as out:
        for i, key in enumerate(keys):
            out.write(f"INSERT {key} {i}\n")
        

  
        for key in keys:
            out.write(f"FIND {key}\n")

    print(f"Creat file '{output_commands_file}' ({len(keys) * 2} comand.")

if __name__ == "__main__":
    in_file = sys.argv[1] if len(sys.argv) > 1 else "keys.txt"
    out_file = sys.argv[2] if len(sys.argv) > 2 else "commands.txt"
    convert_keys_to_commands(in_file, out_file)
