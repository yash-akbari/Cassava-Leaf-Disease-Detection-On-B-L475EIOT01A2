#!/bin/bash
# Setup script for AiRunner environment

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
STEDGEAI_CORE_DIR="C:\ST\STEdgeAI\4.0"
AIRUNNER_PATH="${STEDGEAI_CORE_DIR}\scripts\ai_runner"

# Activate virtual environment
source "$PROJECT_DIR/venv/Scripts/activate"

# Set PYTHONPATH to include AiRunner package
export PYTHONPATH="${AIRUNNER_PATH};${PYTHONPATH}"

# Set environment variable for protobuf compatibility if needed
# export PROTOCOL_BUFFERS_PYTHON_IMPLEMENTATION=python

echo "AiRunner environment configured"
echo "  Project: $PROJECT_DIR"
echo "  ST Edge AI: $STEDGEAI_CORE_DIR"
echo "  PYTHONPATH: $PYTHONPATH"
