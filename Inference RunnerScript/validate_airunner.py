#!/usr/bin/env python
"""
AiRunner validation script for B-L475E-IOT01A2 model
Validates setup and allows testing with generated C-model
"""

import sys
import argparse
from pathlib import Path

try:
    from stm_ai_runner import AiRunner
    import numpy as np
except ImportError as e:
    print(f"Error: Failed to import AiRunner. Check PYTHONPATH setup.")
    print(f"Details: {e}")
    sys.exit(1)


def main():
    parser = argparse.ArgumentParser(description='Validate AiRunner setup')
    parser.add_argument(
        '-d', '--desc',
        default='lib:./st_ai_ws',
        help='Descriptor: "lib:./st_ai_ws" (host) or "serial" (board)'
    )
    parser.add_argument(
        '--batch-size',
        type=int,
        default=1,
        help='Batch size for inference'
    )
    parser.add_argument(
        '--mode',
        default='per_layer',
        choices=['io_only', 'per_layer', 'per_layer_with_data'],
        help='Profiling mode'
    )

    args = parser.parse_args()

    # Create AiRunner object
    runner = AiRunner()

    print(f"Connecting to: {args.desc}")
    runner.connect(args.desc)

    if not runner.is_connected:
        print(f"Error: Connection failed")
        print(f"Details: {runner.get_error()}")
        sys.exit(1)

    print("[OK] Connected successfully\n")

    # Display model summary
    runner.summary()

    # Get model info
    model_info = runner.get_info()
    input_details = runner.get_input_infos()
    output_details = runner.get_output_infos()

    print(f"\nModel: {model_info['name']}")
    print(f"Inputs: {len(input_details)}")
    for i, inp in enumerate(input_details):
        print(f"  [{i}] {inp['name']}: shape={inp['shape']}, dtype={inp['type']}")

    print(f"Outputs: {len(output_details)}")
    for i, out in enumerate(output_details):
        print(f"  [{i}] {out['name']}: shape={out['shape']}, dtype={out['type']}")

    # Generate random inputs and perform inference
    print(f"\nPerforming inference (batch_size={args.batch_size})...")
    inputs = runner.generate_rnd_inputs(batch_size=args.batch_size)

    # Map mode string to AiRunner.Mode enum
    mode_map = {
        'io_only': AiRunner.Mode.IO_ONLY,
        'per_layer': AiRunner.Mode.PER_LAYER,
        'per_layer_with_data': AiRunner.Mode.PER_LAYER_WITH_DATA
    }
    mode = mode_map[args.mode]

    outputs, profiler = runner.invoke(inputs, mode=mode)

    print("\n[OK] Inference completed")
    print(f"Outputs: {len(outputs)}")
    for i, out in enumerate(outputs):
        print(f"  [{i}] shape={out.shape}, dtype={out.dtype}")

    # Display profiling info
    print("\nProfiling Information:")
    runner.print_profiling(inputs, profiler, outputs)

    # Cleanup
    runner.disconnect()
    print("\n[OK] Disconnected")


if __name__ == '__main__':
    main()
