# Setup script for AiRunner environment (PowerShell)

$ProjectDir = Get-Location
$StEdgeAiDir = "C:\ST\STEdgeAI\4.0"
$AiRunnerPath = "$StEdgeAiDir\scripts\ai_runner"

# Activate virtual environment
& "$ProjectDir\venv\Scripts\Activate.ps1"

# Set PYTHONPATH to include AiRunner package
$env:PYTHONPATH = "$AiRunnerPath;$($env:PYTHONPATH)"

# Set environment variable for protobuf compatibility if needed
# $env:PROTOCOL_BUFFERS_PYTHON_IMPLEMENTATION = "python"

Write-Host "AiRunner environment configured" -ForegroundColor Green
Write-Host "  Project: $ProjectDir"
Write-Host "  ST Edge AI: $StEdgeAiDir"
Write-Host "  PYTHONPATH: $($env:PYTHONPATH)"
