from pydantic import BaseModel, Field
from typing import Optional

class MSMERegistration(BaseModel):
    company_name: str = Field(..., min_length=3, max_length=100)
    udyam_number: str = Field(..., pattern=r"^UDYAM-[A-Z]{2}-\d{2}-\d{7}$")
    turnover_in_crores: float = Field(..., ge=0.0)
    investment_in_plant: float = Field(..., ge=0.0)
    enterprise_type: Optional[str] = "Micro"

