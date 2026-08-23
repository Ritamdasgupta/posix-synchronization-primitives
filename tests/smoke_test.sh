#!/usr/bin/env bash
set -euo pipefail

build_directory=$(realpath "${1:-build}")
test_root=$(mktemp -d)
trap 'rm -rf "$test_root"' EXIT

test_producer_consumer() {
    local work_directory="$test_root/producer-consumer"
    mkdir -p "$work_directory"
    seq 1 250 > "$work_directory/input-part1.txt"
    printf '0\n' >> "$work_directory/input-part1.txt"

    (
        cd "$work_directory"
        timeout 10s "$build_directory/producer-consumer"
    )

    local output_file="$work_directory/output-part1.txt"
    test "$(wc -l < "$output_file")" -eq 250
    sed -n 's/^Consumed:\[\([0-9][0-9]*\)\],Buffer-State:\[.*\]$/\1/p' "$output_file" \
        > "$work_directory/consumed.txt"
    seq 1 250 > "$work_directory/expected.txt"
    diff -u "$work_directory/expected.txt" "$work_directory/consumed.txt"
    tail -n 1 "$output_file" | grep -q '^Consumed:\[250\],Buffer-State:\[\]$'
}

test_reader_writer_policy() {
    local binary_name=$1
    local output_name=$2
    local work_directory="$test_root/$binary_name"
    local reader_count=12
    local writer_count=4

    mkdir -p "$work_directory"
    printf 'Initial contents\n' > "$work_directory/shared-file.txt"

    (
        cd "$work_directory"
        timeout 10s "$build_directory/$binary_name" "$reader_count" "$writer_count"
    )

    local output_file="$work_directory/$output_name"
    test "$(grep -c '^Reading,Number-of-readers-present:\[[1-9][0-9]*\]$' "$output_file")" \
        -eq "$reader_count"
    test "$(grep -c '^Writing,Number-of-readers-present:\[0\]$' "$output_file")" \
        -eq "$writer_count"
    test "$(wc -l < "$output_file")" -eq $((reader_count + writer_count))
    test "$(grep -c '^Hello world!$' "$work_directory/shared-file.txt")" -eq "$writer_count"
}

test_producer_consumer
test_reader_writer_policy reader-preference output-reader-pref.txt
test_reader_writer_policy writer-preference output-writer-pref.txt

printf 'Synchronization smoke tests passed.\n'