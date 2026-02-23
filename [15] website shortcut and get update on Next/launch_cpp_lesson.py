import subprocess
import os

# List of W3Schools C++ lesson URLs in order
cpp_lessons = [
    "https://www.w3schools.com/cpp/default.asp",
    "https://www.w3schools.com/cpp/cpp_intro.asp",
    "https://www.w3schools.com/cpp/cpp_syntax.asp",
    "https://www.w3schools.com/cpp/cpp_output.asp",
    "https://www.w3schools.com/cpp/cpp_comments.asp",
    "https://www.w3schools.com/cpp/cpp_variables.asp",
    "https://www.w3schools.com/cpp/cpp_data_types.asp",
    "https://www.w3schools.com/cpp/cpp_constants.asp",
    "https://www.w3schools.com/cpp/cpp_operators.asp",
    "https://www.w3schools.com/cpp/cpp_strings.asp",
    "https://www.w3schools.com/cpp/cpp_booleans.asp",
    "https://www.w3schools.com/cpp/cpp_if_else.asp",
    "https://www.w3schools.com/cpp/cpp_switch.asp",
    "https://www.w3schools.com/cpp/cpp_while_loop.asp",
    "https://www.w3schools.com/cpp/cpp_for_loop.asp",
    "https://www.w3schools.com/cpp/cpp_break_continue.asp",
    # ... add more as needed
]

# Path to progress file
progress_file = "cpp_progress.txt"

# Read current progress
if os.path.exists(progress_file):
    with open(progress_file, "r") as f:
        index = int(f.read().strip())
else:
    index = 0

# Clamp index to max lessons
if index >= len(cpp_lessons):
    print("🎉 You've finished all lessons!")
    index = len(cpp_lessons) - 1

# Get the current lesson URL
lesson_url = cpp_lessons[index]

# Path to Chrome executable
chrome_path = r'"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe"'

# Build the Chrome command with --app
command = f'{chrome_path} --app="{lesson_url}"'

# Launch the lesson in Chrome app window
subprocess.Popen(command)

# Increment index for next run
next_index = index + 1 if index + 1 < len(cpp_lessons) else index

# Save updated progress
with open(progress_file, "w") as f:
    f.write(str(next_index))
